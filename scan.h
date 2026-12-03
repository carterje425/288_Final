#ifndef SCAN_H_
#define SCAN_H_

#include <stdint.h>

typedef struct{
    float sound_dist;  //distance from ping
    int IR_raw_val;  //raw adc value (0-4095)
    float ir_dist;   //converted from adc (need to calibrate)
} scan_data_t;

void scan_init(void);

void servo_move(uint16_t degrees);

void scan_angle(uint16_t angle, scan_data_t *sensor_data);



#endif
