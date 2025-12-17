#ifndef ENCODER_H
#define ENCODER_H

#include <stdbool.h>

#define CCW (-1)
#define CW (1)
#define None (0)


#define ENC_DEFAULT_CHIP "gpiochip2"
#define ENC_BTN_CHIP "gpiochip2"
#define ENC_DEFAULT_EDGES_PER_DETENT 4
#define GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP 0
#define SAMPLE_US  500
#define DBLREAD_US 200
#define SETTLE_US  800
#define ENC_BTN 10
#define ENC_LINE_A 8  
#define ENC_LINE_B 7  


#define ENC_DEFAULT_EDGES_PER_DETENT 4             
#define ENC_DEFAULT_DEBOUNCE_ns (2L*1000*1000L)


bool Enc_init(const char *chip, int a, int b, int edges_per_detent);
int Enc_get_direction(int timeout_ms);
bool isButtonPressed(void); 
void Enc_shutdown(void);


#endif