#ifndef ACCELEROMETER_H
#define ACCELEROMETER_H
#include <stdbool.h>


#define BASELINE_SAMPLES 64      // samples to average at rest
#define HIT_THRESHOLD 200     // use to increase or decrease the sensitivity of the sensor
//the higher the value the more fdorce required to get the value from the accelerometer
#define DEBOUNCE_MS 120

typedef enum {
    HIT_NONE = 0,
    HIT_X,
    HIT_Y,
    HIT_Z
} HitAxis;

bool Accelerometer_init(void);
void Accelerometer_cleanup(void);
void Accelerometer_readRaw(int *x, int *y, int *z);
HitAxis Accelerometer_hit_axis(void);


#endif
