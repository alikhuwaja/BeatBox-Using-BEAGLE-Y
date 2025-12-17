#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdbool.h>
#include <signal.h>
#include <unistd.h>
#include <stdint.h>
#include <time.h>

#include "audioMixer.h"
#include "beatbox.h"
#include "server.h"
#include "hal/periodTimer.h"
#include "hal/encoder.h"
#include "hal/joystick.h"
#include "hal/accelerometer.h"
#include "hal/spi.h"

#define VOL_STEP 5
#define BPM_STEP 5
#define VOL_DEBOUNCE_MS 120

#define STATUS_MS 1000

#define THREAD_SLEEP_US 10000

static volatile bool stop = false;
bool isOn;

static void signal_to_stop(int sig){

    (void)sig;
    stop= true;
}


typedef enum{
    OFF=0,
    ROCK=1,
    CUSTOM=2,
    COUNT
}BeatMode;


static void sleep_ms(long ms)
{
    struct timespec ts;
    ts.tv_sec  = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;  
    nanosleep(&ts, NULL);
}


static const char* modeName(BeatMode m)
{
    switch (m) 
    {
        case OFF:return "Off";
        case ROCK: return "Rock";
        case CUSTOM: return "Custom";
        default: return "Unknown";
    }
}

static inline uint64_t now_ms(void) {
    struct timespec ts; 
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

static BeatMode current_mode =  ROCK;
static int curBpm =  120;

static uint64_t accelLastMs = 0;
static double accelMinMs = 0.0;
static double accelMaxMs = 0.0;
static double accelSumMs = 0.0;
static unsigned accelCount = 0;


static void setMode(BeatMode newMode){

    current_mode=newMode;
    if (current_mode==OFF)
    {
        setBeat(0);
        return;
    }
    if(current_mode==ROCK)
    {
        setBeat(1);
        return;
    }
    if (current_mode==CUSTOM)
    {
        setBeat(2);
        return;
    }
}


static void setBpmClamped(int newBpm) {

    if (newBpm < BPM_MIN)
    {
        newBpm = BPM_MIN;
    }
    if (newBpm > BPM_MAX) 
    {
        newBpm = BPM_MAX;
    }
    curBpm = newBpm;
    setBPM(curBpm);
}


static void change_BPM_Encoder(void)
{
   
    int dir = Enc_get_direction(50);  
    
    if (dir > 0) 
    {
        setBpmClamped(curBpm + BPM_STEP);
        printf("Encoder: CW  -> BPM=%d\n", curBpm);
        fflush(stdout);
    } 
    else if (dir < 0)
    {
        setBpmClamped(curBpm - BPM_STEP);
        printf("Encoder: CCW -> BPM=%d\n", curBpm);
        fflush(stdout);
    }

    static bool lastPressed = false;
    bool pressed = isButtonPressed();

    if (pressed && !lastPressed)
    {
        sleep_ms(50);  // debounce 50 ms

        if (isButtonPressed())
        {
            BeatMode nextBeat = (BeatMode)((current_mode + 1) % COUNT);
            setMode(nextBeat);
            printf("Encoder button: mode -> M%d (%s)\n",(int)current_mode, modeName(current_mode));
            fflush(stdout);
        }
    }
    lastPressed = pressed;
}


static void change_VOL_Joystick (void){

    JoystickDirection dir= Joystick_getDirection();

    if(dir== NONE)
    {
        return;
    }

    int current_volume= AudioMixer_getVolume();
    int change=0;

    if(dir== UP)
    {
        change= VOL_STEP;
    }
    else if(dir== DOWN)
    {
        change=-VOL_STEP;

    }
    else if(dir== LEFT)
    {
        change=0;
    }
    else if(dir== RIGHT)
    {
        change=0;
    }
    else
    {
        change=0;
    }

    if(change !=0)
    {
        current_volume = current_volume+change;
        if(current_volume>AUDIOMIXER_MAX_VOLUME )
        {
            current_volume =  AUDIOMIXER_MAX_VOLUME;
        }
        if(current_volume <0)
        {
            current_volume=0;
        }
        AudioMixer_setVolume(current_volume);
        printf("Joystick: volume -> %d\n", current_volume);
        fflush(stdout);
    }
}


static void update_accel_timing(void)
{
    uint64_t now= now_ms();
    if(accelLastMs!=0)
    {
        double dt= (double)(now-accelLastMs);

        if((accelCount ==0) || (dt < accelMinMs))
        {
            accelMinMs = dt;
        }

        if((accelCount ==0) || (dt > accelMaxMs))
        {
            accelMaxMs = dt;
        }
        accelCount++;
        accelSumMs =  accelSumMs+ dt;
    }
    accelLastMs= now;
}

static void beat_accel(void){

    update_accel_timing();

    HitAxis hit= Accelerometer_hit_axis();

    if(hit== HIT_NONE)
    {
        return;
    }
    if(hit== HIT_X)
    {
        playSnare();
    }
    else if(hit== HIT_Y)
    {
        playHiHat();
    }
    else if(hit== HIT_Z)
    {
        playBase();
    }
}

static void print_status(void)
{
    int vol= AudioMixer_getVolume();
    int beatNum= getBeatNum();
    int beatBPM= getBPM();

    Period_statistics_t audioStats;
    Period_statistics_t accelStats;


    Period_getStatisticsAndClear(PERIOD_EVENT_AUDIO_BUFFER, &audioStats);
    Period_getStatisticsAndClear(PERIOD_EVENT_ACCEL_SAMPLE, &accelStats);

    printf("M%d %dbpm vol:%d " "Audio[%.3f, %.3f] avg %.3f/%d  " "Accel[%.3f, %.3f] avg %.3f/%d\n",
           beatNum, beatBPM, vol,
           audioStats.minPeriodInMs,audioStats.maxPeriodInMs,audioStats.avgPeriodInMs,audioStats.numSamples,
           accelStats.minPeriodInMs,accelStats.maxPeriodInMs,accelStats.avgPeriodInMs,accelStats.numSamples);

    fflush(stdout);

}


int main(void)
{
    isOn=true;

    signal(SIGINT, signal_to_stop);
    Period_init();
    AudioMixer_init();
    beatBox_init();
    spi_init();
    server_init();

    bool encodeinit= Enc_init(ENC_DEFAULT_CHIP, ENC_LINE_A, ENC_LINE_B, ENC_DEFAULT_EDGES_PER_DETENT);
    if(encodeinit == false)
    {
        fprintf(stderr, "ERROR: Encoder init failed.\n");
        goto cleanup;
    }
    bool accinit= Accelerometer_init();
    if(accinit== false)
    {
        fprintf(stderr, "ERROR: Accelerometer init failed.\n");
        goto cleanup;
    }


    Joystick_init();

    setBpmClamped(curBpm);
    setMode(ROCK);
    AudioMixer_setVolume(80);

    printf("ENSC351 BeatBox \n");
    printf("Encoder: rotate -> BPM +/- %d, button -> change mode\n", BPM_STEP);
    printf("Joystick: LEFT/RIGHT -> vol +/-5\n");
    printf("Accelerometer: X=snare, Y=hi-hat, Z=kick\n");
    printf("Press Ctrl+C to quit.\n\n");

    uint64_t lastStatus = now_ms();


    while(!stop && isOn)
    {
        change_BPM_Encoder();
        change_VOL_Joystick();
        beat_accel();

        uint64_t now = now_ms();
        if (now - lastStatus >= STATUS_MS) 
        {
            print_status();
            lastStatus = now;
        }
        sleep_ms(5);
    }

    cleanup:
    printf("Shutting down...\n");
    Accelerometer_cleanup();
    Joystick_cleanup();
    Enc_shutdown();
    beatBox_cleanup();
    AudioMixer_cleanup();
    Period_cleanup();
    spi_cleanup();
    server_cleanup();
    printf("All HAL Modules Cleaned up Sucessfully\n");
    return 0;


}






//compilation notes:

//host: 
//rm -rf /home/ali/ensc351/public/as3 
//cp -r /home/ali/ensc351/work/as3 /home/ali/ensc351/public/


//on beage:
//mountNFS.sh

//cd /mnt/remote/as3/cmake_starter

//gcc -Wall -g -std=c99 -D_POSIX_C_SOURCE=200809L     -Iapp/include -Ihal/include     app/src/main.c    app/src/periodTimer.c     app/src/audioMixer.c     app/src/beatbox.c     app/src/badmath.c     hal/src/encoder.c     hal/src/joystick.c     hal/src/accelerometer.c     hal/src/button.c     -o BeatBox     -lgpiod -lasound -lpthread



    

