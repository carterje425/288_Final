#include "scan.h"
#include "Timer.h"
#include "lcd.h"
#include <stdio.h>
#include "open_interface.h"
#include <stdint.h>
#include "uart.h"


#define BLACK_THRESHOLD 200
#define WHITE_THRESHOLD 2700






int main(void) {
    timer_init();
    lcd_init();
    uart_init();
    scan_init();


    oi_t *sensor_data = oi_alloc();
    oi_init(sensor_data);



    servo_move(90);  //test servo values in scan.c before getting to actual scanning
    timer_waitMillis(200);



    scan_data_t scan_data;
    int angle;
    char input;
    double lost_distance = 0;
    int lost_updates = 0;







        angle=90;
        scan_angle(angle, &scan_data);

        lcd_printf("angle %d deg\nIR raw %d\nping %.2f cm\nir dist %.2f cm", angle, scan_data.IR_raw_val, scan_data.sound_dist, scan_data.ir_dist);
        timer_waitMillis(200);






/*

    scan_data_t scan_data;
    int angle;





    while(1) {
        for(angle=0; angle <= 180; angle +=5){
            scan_angle(angle, &scan_data);

            lcd_printf("angle %d deg\nIR raw %d\nping %.2f cm", angle, scan_data.IR_raw_val, scan_data.sound_dist);


            timer_waitMillis(200);
        }
        for(angle=180; angle>=0; angle -= 5){
            scan_angle(angle, &scan_data);

            lcd_printf("angle %d deg\nIR raw %d\nping %.2f cm", angle, scan_data.IR_raw_val, scan_data.sound_dist);


            timer_waitMillis(200);
        }
    }
*/



















}
