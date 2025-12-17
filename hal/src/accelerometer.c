#include "hal/accelerometer.h"
#include <linux/spi/spidev.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include "hal/periodTimer.h"
#include "hal/spi.h"



static int CH_X =5;
static int CH_Y =6;
static int CH_Z= 7;

static int baseX =0 ;
static int baseY =0; 
static int baseZ = 0;
static uint64_t lastHitX_ms = 0;
static uint64_t lastHitY_ms = 0;
static uint64_t lastHitZ_ms = 0;

static void sleep_us(long us)
{
    struct timespec ts;
    ts.tv_sec  = us / 1000000;
    ts.tv_nsec = (us % 1000000) * 1000L;  
    nanosleep(&ts, NULL);
}


static inline uint64_t now_ms(void) {
    struct timespec ts; 
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}


bool Accelerometer_init(void)
{

    //baseline calibrations

    long totalX=0;
    long totalY=0;
    long totalZ=0;

    for (int i=0; i< BASELINE_SAMPLES;i++)
    {
        Period_markEvent(PERIOD_EVENT_ACCEL_SAMPLE);
        int x= read_ch(CH_X);
        Period_markEvent(PERIOD_EVENT_ACCEL_SAMPLE);
        int y= read_ch(CH_Y);
        Period_markEvent(PERIOD_EVENT_ACCEL_SAMPLE);
        int z= read_ch(CH_Z);

        if(x <0 || y<0 ||z<0)
        {
            fprintf(stderr, "Accelerometer: ADC read error during baseline\n");
            Accelerometer_cleanup();
            return false;
        }

        totalX= totalX+x;
        totalY= totalY+y;
        totalZ= totalZ+z;

        sleep_us(5000);
    }

    baseX = (int)(totalX / BASELINE_SAMPLES);
    baseY = (int)(totalY / BASELINE_SAMPLES);
    baseZ = (int)(totalZ / BASELINE_SAMPLES);


    printf("Accelerometer baseline: X=%d Y=%d Z=%d\n", baseX, baseY, baseZ);
    return true;
}

void Accelerometer_cleanup(void)
{

}

void Accelerometer_readRaw(int *x, int *y, int *z)
{
    if (!x || !y || !z) 
    {
        return;
    }

    Period_markEvent(PERIOD_EVENT_ACCEL_SAMPLE);
    *x = read_ch(CH_X);
    Period_markEvent(PERIOD_EVENT_ACCEL_SAMPLE);
    *y = read_ch(CH_Y);
    Period_markEvent(PERIOD_EVENT_ACCEL_SAMPLE);
    *z = read_ch(CH_Z);

}

HitAxis Accelerometer_hit_axis(void)
{


    int x,y,z;

    Accelerometer_readRaw(&x, &y, &z);
    if(x<0||y<0||z<0)
    {
        return HIT_NONE;
    }
    
    int dx= x -baseX;
    int dy= y -baseY;
    int dz= z- baseZ;

    if (dx <0)
    {
        dx = -dx;
    }

    if (dy <0)
    {
        dy = -dy;
    } 
    if (dz <0)
    {
        dz= -dz;
    }

    int maximum_value=dx;
    HitAxis axis= HIT_X;

    if(dy > maximum_value)
    {
        maximum_value= dy;
        axis= HIT_Y;
    }
    if(dz > maximum_value)
    {
        maximum_value=dz;
        axis= HIT_Z;
    }

    if(maximum_value < HIT_THRESHOLD)
    {
        return HIT_NONE;
    }
    uint64_t now = now_ms();

    switch (axis) 
    {
    case HIT_X:
        if (now - lastHitX_ms < DEBOUNCE_MS) 
        {
            return HIT_NONE;
        }

        lastHitX_ms = now;
        break;
    case HIT_Y:
        if (now - lastHitY_ms < DEBOUNCE_MS) 
        {
            return HIT_NONE;
        }

        lastHitY_ms = now;
        break;
    case HIT_Z:
        if (now - lastHitZ_ms < DEBOUNCE_MS) 
        {
            return HIT_NONE;
        }
        lastHitZ_ms = now;
        break;
    default:
        return HIT_NONE;
    }

    return axis;
}




