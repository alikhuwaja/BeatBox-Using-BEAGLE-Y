//#include "/home/ali/ensc351/work/as1/cmake_starter/hal/include/hal/joystick.h"
#include "hal/joystick.h"
#include "hal/spi.h"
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


static int CH_X = 0;
static int CH_Y = 1;

static int s_midX = 0, s_midY = 0;
static int s_thr = -1;


static void sleep_us(long us)
{
    struct timespec ts;
    ts.tv_sec  = us / 1000000;
    ts.tv_nsec = (us % 1000000) * 1000L;  
    nanosleep(&ts, NULL);
}

void Joystick_init(void)
{

    long sumX = 0, sumY = 0;
    const int N = 32;
    for (int i = 0; i < N; i++) {
        int vx = read_ch(CH_X);
        int vy = read_ch(CH_Y);
        if (vx < 0 || vy < 0) break;
        sumX += vx;
        sumY += vy;
        sleep_us(2000);
    }
    s_midX = (int)(sumX / N);
    s_midY = (int)(sumY / N);
    s_thr = (int)(0.12 * 4095);
}

void Joystick_cleanup(void)
{



}

JoystickDirection Joystick_getDirection(void)
{

    int x = read_ch(CH_X);
    int y = read_ch(CH_Y);
    if (x < 0 || y < 0) { sleep_us(JOY_READ_DELAY_US); return NONE; }

    //printf("joystick: %d, %d\n",x,y);

    int dx = x - s_midX;
    int dy = y - s_midY;
    JoystickDirection dir = NONE;

    if (abs(dy) >= abs(dx)) {
        if (dy > s_thr) dir = UP;
        else if (dy < -s_thr) dir = DOWN;
    } else {
        if (dx > s_thr) dir = RIGHT;
        else if (dx < -s_thr) dir = LEFT;
    }
    sleep_us(JOY_READ_DELAY_US);
    return dir;
}

bool Joystick_isPressed(void)
{
    return Joystick_getDirection() != NONE;
}
