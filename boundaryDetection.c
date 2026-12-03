#include "adc.h"
#include "lcd.h"
#include "servo.h"
#include "timer.h"
#include "button2.h"
#include "ping.h"
#include "open_interface.h"
#include "movement.h"
#include "uart_extra_help.h"
#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#define BLACK_THRESHOLD 200
#define WHITE_THRESHOLD 2700

int main(void)
{
    uart_init(115200);
    timer_init();
    lcd_init();

    oi_t *sensor_data = oi_alloc();
    oi_init(sensor_data);

    char input;

    double lost_distance = 0;
    int lost_updates = 0;

    while (1)
    {
        input = uart_receive();
        if(input == 'm'){
            while(1){
                oi_setWheels(70, 70);
            // Black surface or cliff: STOP
                if (sensor_data->cliffLeftSignal < BLACK_THRESHOLD ||
                        sensor_data->cliffFrontLeftSignal < BLACK_THRESHOLD ||
                        sensor_data->cliffFrontRightSignal < BLACK_THRESHOLD ||
                        sensor_data->cliffRightSignal < BLACK_THRESHOLD ||
                        sensor_data->cliffLeft ||
                        sensor_data->cliffFrontLeft ||
                        sensor_data->cliffFrontRight ||         //probably dont need a cliff detector since there isn't actually a hole
                        sensor_data->cliffRight)
                    {
                        oi_setWheels(0, 0);
                        lcd_printf("BLACK HOLE");
                        break;
                    }

                    // Object HIT: STOP
                    if (sensor_data->bumpLeft ||
                        sensor_data->bumpRight)

                    {
                        oi_setWheels(0, 0);
                        lcd_printf("SAFETY STOP");
                        break;
                    }

                    // Unexpected border: STOP
                    if (sensor_data->cliffFrontLeftSignal > WHITE_THRESHOLD ||
                        sensor_data->cliffFrontRightSignal > WHITE_THRESHOLD ||
                        sensor_data->cliffRightSignal > WHITE_THRESHOLD)
                    {
                        oi_setWheels(0, 0);
                        lcd_printf("NEW BORDER");
                        break;
                    }




            }
        }

    }

    return 0;

}
