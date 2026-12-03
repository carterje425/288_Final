#include "movement.h"



#define STOP_DISTANCE 5.0
#define MOVE_STEP 5
#define DRIVE_SPEED 120
#define TURN_SPEED 90



void stop_bot(oi_t *sensor)
{
    oi_update(sensor);
    oi_setWheels(0, 0);
}


void move_forward(oi_t *sensor, int cm)
{

    float moved = 0;

    oi_update(sensor);

    while (moved < cm * 10.0)
    {

        if (sensor->bumpLeft || sensor->bumpRight)
        {

            stop_bot(sensor);

            //uart_sendStr("Bumper hit - stopping\r\n");

           // return 0;

        }

        oi_setWheels(DRIVE_SPEED, DRIVE_SPEED);

        oi_update(sensor);

        if (sensor->distance > 0)
        {
            moved += sensor->distance;
        }

    }

    stop_bot(sensor);

   // return 1;

}

// Back up a short distance when needed.

void move_backward(oi_t *sensor, int cm)
{

    float moved = 0;

    while (moved < cm * 10.0)
    {

        oi_setWheels(-DRIVE_SPEED, -DRIVE_SPEED);

        oi_update(sensor);

        if (sensor->distance < 0)
        {
            moved -= sensor->distance;
        }

    }

    stop_bot(sensor);

}

// Rotate the robot left while checking the wheel sensor angle.

void turn_counterclockwise(oi_t *sensor, int degrees)
{

    float turned = 0;

    while (turned < degrees)
    {

        oi_setWheels(-TURN_SPEED, TURN_SPEED);

        oi_update(sensor);

        if (sensor->angle > 0)
        {
            turned += sensor->angle;
        }

    }

    stop_bot(sensor);

}

// Rotate the robot right while checking the wheel sensor angle.

void turn_clockwise(oi_t *sensor, int degrees)
{

    float turned = 0;

    while (turned < degrees)
    {

        oi_setWheels(TURN_SPEED, -TURN_SPEED);

        oi_update(sensor);

        if (sensor->angle < 0)
        {
            turned -= sensor->angle;
        }

    }

    stop_bot(sensor);

}

/*

 void move_forward(oi_t *sensor, int centimeters)
 {
 double sum = 0;
 oi_setWheels(200, 200);
 while(sum < centimeters * 10)
 {
 oi_update(sensor);
 sum += sensor->distance;
 }
 oi_setWheels(0, 0);
 }





 void move_backward(oi_t *sensor, int centimeters)
 {
 double sum = 0;
 oi_setWheels(-200, -200);
 while(sum < centimeters * 10)
 {
 oi_update(sensor);
 sum -= sensor->distance;
 }
 oi_setWheels(0, 0);
 }






 void turn_clockwise(oi_t *sensor, int degrees)
 {
 double sum = 0;
 oi_setWheels(-100, 100);
 while(sum > -degrees)
 {
 oi_update(sensor);
 sum += sensor->angle;
 }
 oi_setWheels(0, 0);
 }





 void turn_counterclockwise(oi_t *sensor, int degrees)
 {
 double sum = 0;
 oi_setWheels(100, -100);
 while(sum < degrees)
 {
 oi_update(sensor);
 sum += sensor->angle;
 }
 oi_setWheels(0, 0);
 }
 */
