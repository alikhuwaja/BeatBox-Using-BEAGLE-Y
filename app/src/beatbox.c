#include "beatbox.h"
#include "audioMixer.h"
#include "hal/periodTimer.h"
#include <stdbool.h>
#include <pthread.h>
#include <time.h>
#include <stdio.h> 
#include <unistd.h>

#define DEFAULT_BEAT 1
#define NONE_BEAT 0
#define ROCK_BEAT 1
#define TOMTOM_BEAT 2


#define CONVERT_BPM 60000  //convert min/BPM -> ms/BPM
#define DEFAULT_BPM 120

// Playback threading
void* beatBoxThread(void* arg);
static _Bool stopping = false;
static pthread_t beatBoxThreadId;

static int bpm;
int beatSelection;

static wavedata_t hiHatWav;
static wavedata_t BaseWav;
static wavedata_t TomLowSoftWav;
static wavedata_t SnareWav;
static wavedata_t BaseLowWav;


#ifndef SLEEPTIME
#define SLEEPTIME

static void sleepForMs(long long delayInMs)
{
const long long NS_PER_MS = 1000 * 1000;
const long long NS_PER_SECOND = 1000000000;
long long delayNs = delayInMs * NS_PER_MS;
int seconds = delayNs / NS_PER_SECOND;
int nanoseconds = delayNs % NS_PER_SECOND;
struct timespec reqDelay = {seconds, nanoseconds};
nanosleep(&reqDelay, (struct timespec *) NULL);
}

#endif


void beatBox_init(void){

    printf("Starting up Beat Box...\n");

    bpm=DEFAULT_BPM;

    AudioMixer_readWaveFileIntoMemory("./wave-files/100053__menegass__gui-drum-cc.wav",&hiHatWav);
    AudioMixer_readWaveFileIntoMemory("./wave-files/100051__menegass__gui-drum-bd-hard.wav",&BaseWav);
    AudioMixer_readWaveFileIntoMemory("./wave-files/100059__menegass__gui-drum-snare-soft.wav",&SnareWav);
    AudioMixer_readWaveFileIntoMemory("./wave-files/100065__menegass__gui-drum-tom-lo-soft.wav",&TomLowSoftWav);
    AudioMixer_readWaveFileIntoMemory("./wave-files/100065__menegass__gui-drum-tom-lo-soft.wav",&BaseLowWav);

    pthread_create(&beatBoxThreadId, NULL, beatBoxThread, NULL);

    return;
}


int getBPM(void){
    return bpm;
}

int getBeatNum(void){
    return beatSelection;
}

void setBeat(int beatNum){

    beatSelection=beatNum;
    
    return;
}

void setBPM(int newBPM){
    bpm=newBPM;
    return;
}

void* beatBoxThread(void* arg){

    beatSelection=DEFAULT_BEAT;

    while(stopping==false){

        switch (beatSelection)
        {
        case NONE_BEAT:
            
            sleepForMs((CONVERT_BPM/bpm)*4);

            break;

        case ROCK_BEAT:
            
            loadRockBeat();

            break;
        
        case TOMTOM_BEAT:
            
            loadTomTomBeat();

            break;
        
        default:
            break;
        }
    }

    pthread_exit(0);
}


void playHiHat(void){
    AudioMixer_queueSound(&hiHatWav);
    return;
}

void playSnare(void){
    AudioMixer_queueSound(&SnareWav);
    return;
}

void playBase(void){
    AudioMixer_queueSound(&BaseLowWav);
    return;
}


void loadRockBeat(void){

    AudioMixer_queueSound(&hiHatWav); //beat 1
    AudioMixer_queueSound(&BaseWav);
    sleepForMs((CONVERT_BPM/bpm)*0.5);
    AudioMixer_queueSound(&hiHatWav); //beat 1.5
    sleepForMs((CONVERT_BPM/bpm)*0.5);
    AudioMixer_queueSound(&hiHatWav); //beat 2
    AudioMixer_queueSound(&SnareWav);
    sleepForMs((CONVERT_BPM/bpm)*0.5);
    AudioMixer_queueSound(&hiHatWav); //beat 2.5
    sleepForMs((CONVERT_BPM/bpm)*0.5);
    
    return;
}

void loadTomTomBeat(void){

    AudioMixer_queueSound(&SnareWav);       //beat 1
    AudioMixer_queueSound(&BaseLowWav);
    sleepForMs((CONVERT_BPM/bpm)*0.5);
    AudioMixer_queueSound(&SnareWav);       //beat 1.5
    sleepForMs((CONVERT_BPM/bpm)*0.5);
    AudioMixer_queueSound(&TomLowSoftWav);
    AudioMixer_queueSound(&SnareWav);
    sleepForMs((CONVERT_BPM/bpm)*0.5);
    AudioMixer_queueSound(&SnareWav);       //beat 2
    AudioMixer_queueSound(&BaseLowWav);
    sleepForMs((CONVERT_BPM/bpm)*0.5);      //beat 2.5
    
    return;
}


void beatBox_cleanup(void){

    printf("Cleaning up Beat Box...\n");

    stopping=true;

    pthread_join(beatBoxThreadId, NULL);

    AudioMixer_freeWaveFileData(&hiHatWav);
    AudioMixer_freeWaveFileData(&BaseWav);
    AudioMixer_freeWaveFileData(&SnareWav);
    AudioMixer_freeWaveFileData(&TomLowSoftWav);
    AudioMixer_freeWaveFileData(&BaseLowWav);

    return;
}