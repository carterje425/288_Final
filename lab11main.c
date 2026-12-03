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

float raw_adc_to_distance(int rawADC);
#define _PART0 0
#define _PART1 1



#define ping_error_multiplier 0.94



#define ir_object_threshold 11
#define ping_object_threshold 1.5
#define object_gap 15
#define error_multiplier 0.6
#define ninetyDegrees 65
#define distance_subtractor 6

char destination[90];
float clean_IR[91];
float clean_PING[91];

float sensor_data_arrayIR[91];
float sensor_data_arrayPING[91];

float IR_to_distance(int rawIR); //prototype
void Clean_Data(const float unclean_arr[91], float clean_arr[91]);
void Object_Detection(const float clean_arr[91]);
int min_object_detector();
void autonomous_Move(oi_t*sensor);
void makePlan();
void  toggleMode();
void moveFowardlab8(oi_t*sensor, int centimeters);
void scan();
void miniScan();


typedef struct{
    bool hit_object;
    int theIndex;
    float theDistance;
    int thePointAngle;
    bool awaitingInput;

}Plan;

Plan thePlan;

//void putty_puts(char data[]);
typedef struct{
        int object_num;
        int start_angle;
        int center_angle;
        int end_angle;
        int radial_width;
        float linear_width;
        float distance;
    }Object;

Object objects[10];


typedef enum{
    auto_mode,
    manual_mode
}Mode;

Mode mode  = manual_mode;

//bool toggle_auto = false;
int objectCount = 0;




int main(){

    //int sample_arr[16];

    oi_t *sensor_data = oi_alloc();
    uart_init(115200);
    oi_init(sensor_data);
    timer_init();
    adc_init();
    lcd_init();
    ping_init();
    timer_waitMillis(300);
    servo_init();
    servo_move(0);
    lcd_printf("moved to 0");





#if _PART0
int match = 299863; //start at 90 degreees    320000 - 1.5ms high pulse 24000 ticks   (cybot 20 90 is 298, therethical is 296
int max_match = 313543;     //0 deg
int min_match = 286181;  // 180 deg
int ticks_per_degree = 89;
int ticks_per_5degree = 444;
int direction = -1;

button_init();
    


    int testvariable = 0;


    while(1){

        lcd_printf("%d" , button_getButton());
        testvariable++;

        int btn = button_getButton();
       if(btn == 1){

           if(direction == 1 ){
              match -= ticks_per_degree;
           }
           else if(direction == -1 ){
              match += ticks_per_degree;
           }
           servo_set_match(match);
           lcd_printf("new match: %d", match);

       }
       if(btn == 2){
           if(direction == 1){
                         match -= ticks_per_5degree;
                      }
                      else if(direction == -1 ){
                         match += ticks_per_5degree;
                      }
                      servo_set_match(match);
                      lcd_printf("new match: %d", match);


              }
       if(btn == 3){
           direction *= -1;


              }
       if(btn == 4){
           if(direction == 1 ){
                         match = min_match;
                      }
                      else{
                         match = max_match;
                      }
                      servo_set_match(match);
                      lcd_printf("new match: %d", match);


              }
       timer_waitMillis(100);




    }

}

#endif




#if _PART1




     int i = 0;         //in case of for loop
     int pointAngle = 0;// use this for autonomous

     char input;


     while(1){

         /*part 4
          *  uart_receive_line(rx_buf, sizeof(rx_buf));
          *  if (strcmp(rx_buf, "w") == 0 || strcmp(rx_buf, "W") == 0) {
            lcd_printf("Forward (w)");
            move_forward(sensor_data, 100);
            uart_sendStr("OK: Forward\n");
        }
          *
          *
          *
          *
          *
          *
          */

         //input = cyBot_getByte_blocking();

          input = uart_receive();

          if(input == 'h' && mode != auto_mode){
              mode = auto_mode;
              makePlan();

          }
          else if(input == 'h' && mode == auto_mode){
              if(thePlan.awaitingInput == true){
                  autonomous_Move(sensor_data);
                  thePlan.awaitingInput = false;


              }
              else{
                  sprintf(destination,"No plan available, press h to make scan plan man\r\n");
                  uart_sendStr(destination);
                  mode = manual_mode;

              }
          }
          else if(input == 'm' && mode != manual_mode){
              mode = manual_mode;
              scan();
          }
          else if(mode == manual_mode){
              if(input == 'm'){
                            mode = manual_mode;
                            scan();
                        }
              else if(input == 'l'){
                  miniScan();
              }
              if (input == 'w'){
                       moveFoward(sensor_data, 10);   //20 cm
                   }
                   if (input == 'q'){
                       moveFoward(sensor_data, 2);     //5 cm
                   }
                   if (input == 's'){
                       moveBackward(sensor_data, 5);
                   }

                   if (input == 'a' ){
                       spinBot(sensor_data, 10);
                   }
                   if (input == 'd'){
                       spinBot(sensor_data, -10);
                   }
                   lcd_printf("Got a %c", input);
          }
          else if(input == 't'){
              toggleMode();
          }




         }
     //cyBOT_Scan(pointAngle, &getScan); //point scanner to smallest object for part 1

}
void  toggleMode(){
    if(mode == manual_mode){
        mode = auto_mode;
    }
    else{
        mode = manual_mode;
    }
}

void makePlan(){
    int objectmin = 0;

    scan();
    Object_Detection(clean_IR);     //will analyze our IR data and find the min object as well as point our sensor at the min obj
    objectmin = min_object_detector();

    if(objectmin == -1){
        thePlan.awaitingInput = false;
        sprintf(destination,"No objects detected\r\n");
            uart_sendStr(destination);

    }




    else{sprintf(destination, "My target is: \r\n object: %d distance: %.1lf Angle: %d\r\n", thePlan.theIndex, thePlan.theDistance, thePlan.thePointAngle);
    uart_sendStr(destination);
    sprintf(destination, "Awaiting input\r\n");
    uart_sendStr(destination);
    thePlan.awaitingInput = true;

    servo_move(thePlan.thePointAngle); //point scanner to smallest object
    }

}

void scan(){        //important scan function
    int i = 0;
    int rawIR = 0;
    float distance = 0;

    for( i = 0; i <= 180; i += 2){


                          //cyBOT_Scan(i, &getScan);
                          servo_move(i);

                          int fifoVal = adc_average();
                          distance = raw_adc_to_distance(fifoVal);

                          lcd_printf("ADC: %d\n Dist: %.1lf", fifoVal, distance); //print the adc and the dist

                          //ping distance
                          int pulse_width = ping_read();

                                  float miliseconds = pulse_width/ 16000.0;       //pulse_width divided by clock cycle
                                  float seconds = miliseconds / 1000.0;            //convert to seconds

                                  float ping_distance = (seconds * 34000.0) /2.0; //times speed of sound cm/sec gives total dist
                                  ping_distance *= ping_error_multiplier;
                          //end ping distance
                          sensor_data_arrayIR[i/2] = distance;
                          sensor_data_arrayPING[i/2] = ping_distance;
                          timer_waitMillis(100);

                      }
                      Clean_Data(sensor_data_arrayIR, clean_IR);
                      Clean_Data(sensor_data_arrayPING, clean_PING);

                      uart_sendStr("Angle Ping(cm) IR(cm)\r\n");

                      for (i = 0; i < 91; i++){
                        int angle = i * 2;

                        sprintf(destination, "%d %.2f %.2f\r\n", angle, clean_PING[i], clean_IR[i]);
                        uart_sendStr(destination);
                      }


}
void miniScan(){//mini scan (purely for manual movement), gets directly in front of you

    int i = 0;
        int rawIR = 0;
        float distance = 0;
                    for( i = 80; i <= 110; i += 2){


                        servo_move(i);

                        //ping distance
                                                 int pulse_width = ping_read();

                                                         float miliseconds = pulse_width/ 16000.0;       //pulse_width divided by clock cycle
                                                         float seconds = miliseconds / 1000.0;            //convert to seconds

                                                         float ping_distance = (seconds * 34000.0) /2.0; //times speed of sound cm/sec gives total dist
                                                         ping_distance *= ping_error_multiplier;
                                                 //end ping distance
                        float ping = ping_distance;
                        rawIR = adc_average();
                        distance = IR_to_distance(rawIR);


                        sprintf(destination, "%d %.2lf %.2lf\r\n" ,i, ping , distance);
                        uart_sendStr(destination);
                        timer_waitMillis(100);



                    }
      }

void Object_Detection(const float clean_arr[91]){

    objectCount = 0;

    int currAngle = 0;
    int startIndex = 0;
    int startAngle = 0;
    int centerAngle = 0;
    int endAngle = 0;
    int radialWidth = 0;
    float RADIANwidth = 0.0;
    float distance = 0.0;
    float linearWidth = 0.0;

    //float radian_half = 0.0;
    bool inObject = 0;

    int i = 0;

 //START OBJECT DETECTION
    currAngle = 0;
    for(i = 0; i <= 90; i++){
        if(i > 5 && i < 89){

            //CONDITIONALS TO ENTER OBJECT
            if(inObject == 0 ){
                if( (fabs(clean_arr[i] - clean_arr[i-1]) > object_gap)&&
                    (fabs(clean_arr[i] - clean_arr[i+1]) < ir_object_threshold)&&
                    (fabs(clean_arr[i] - clean_arr[i+2]) < ir_object_threshold)&&
                    (clean_arr[i] < 90))
                    {
                    startIndex = i;
                    inObject = 1;
                    startAngle = startIndex * 2;
                    }
            }
            //CONDTIONAL TO END OBJECT
            else if(inObject == 1){
                if(fabs(clean_arr[i] - clean_arr[i-1]) > object_gap){     //really only need one. if its too different from the previos you are out of that object

                    inObject = 0; //exit and save your object

                    if(currAngle - startAngle >= 12){           //REJECT SMALL OBJECTS, survive through at least 6(maybe not neccesary for the IR?

                        //LINEAR WIDTH CALC
                        radialWidth = currAngle - startAngle;

                        /*radian_half  = (radialWidth/2.0) * M_PI / 180.0;
                        distance = final_array[i-1];                            //right triangle
                        linearWidth = 2 * distance * sinf(radian_half);
*/

                        RADIANwidth = radialWidth * (M_PI / 180.0);
                        float d2 = clean_arr[i-1];
                        float d1 = clean_arr[startIndex];
                        linearWidth = sqrt(pow(d2,2) + pow(d1, 2) - 2.0 * d2 * d1 * cos(RADIANwidth));      //law of cos(proabably more accurate)
                        //END LINEAR WIDTH CALC
                        endAngle = currAngle;                           //save end angle
                        centerAngle = ((startAngle + endAngle) / 2);    //curr angle save for the point part

                        distance = clean_IR[centerAngle/2];           //take the centeragnel index of the pint array and collect it as distance

                        objects[objectCount].object_num = objectCount;
                        objects[objectCount].end_angle = currAngle;
                        objects[objectCount].center_angle = centerAngle;
                        objects[objectCount].start_angle = startAngle;
                        objects[objectCount].distance = distance;
                        objects[objectCount].radial_width = radialWidth;
                        objects[objectCount].linear_width = linearWidth;

                        objectCount++;


                        if( (fabs(clean_arr[i] - clean_arr[i-1]) > object_gap)&&
                                            (fabs(clean_arr[i] - clean_arr[i+1]) < ir_object_threshold)&&          //CHECK AGAIN FOR EDGE CASE WHERE THERE IS AN OBJECT RIGHT AFTER OTHER
                                            (fabs(clean_arr[i] - clean_arr[i+2]) < ir_object_threshold)&&
                                            (clean_arr[i] < 250))
                                            {
                                            startIndex = i;
                                            inObject = 1;
                                            startAngle = startIndex * 2; //assign start angle
                                            }
                    }
                }
            }




        }
        currAngle += 2;
    }
    sprintf(destination, "object count: %d\r\n",  objectCount);
           uart_sendStr(destination);
}
    //END OBJECT FINDER

    //START OBJECT MIN SEARCHER
    int min_object_detector(){
        int pointAngle = 0;
        int j = 0;
        int min_obj_index = 0;

       if(objectCount > 0){
           sprintf(destination,"NUM    DEG          DIST          RADIAL_WIDTH         LINEAR_WIDTH\r\n");
           uart_sendStr(destination);

           for( j = 0; j < objectCount; j++){

               if(objects[j].linear_width < objects[min_obj_index].linear_width){                   //store MINIMUN
                   min_obj_index = j;
               }

               sprintf(destination, "%d     %d           %.1lf         %d                   %.1lf\r\n",       //Print ALL objects
                       objects[j].object_num ,
                       objects[j].start_angle,
                       objects[j].distance,
                       objects[j].radial_width,
                       objects[j].linear_width);
               uart_sendStr(destination);

           }
           uart_sendStr("NUM    DEG          DIST          RADIAL_WIDTH         LINEAR_WIDTH    IS MINIMUM\r\n");



           sprintf(destination, "%d     %d           %.1lf         %d                   %.1lf\r\n",        //print min object
                   objects[min_obj_index].object_num ,
                   objects[min_obj_index].start_angle,
                   objects[min_obj_index].distance,
                   objects[min_obj_index].radial_width,
                   objects[min_obj_index].linear_width);

           uart_sendStr(destination);




           pointAngle = objects[min_obj_index].center_angle; //store the min value's center angle

           //sprintf(destination, "%d\r\n", pointAngle); //print the pointAng
           //uart_sendStr(destination);


           //MODIFY OUR PLAN STRUCT
           thePlan.theDistance = objects[min_obj_index].distance;
           thePlan.thePointAngle = pointAngle;
           thePlan.theIndex = objects[min_obj_index].object_num;
           //END MODIFY PLAN STRUCT


           return min_obj_index;
       }
       return -1;
}

       //END MIN SEARCHER


       //START AUTONOMOUS MOVE FOWARD
       void autonomous_Move(oi_t*sensor){

           int spinDegrees = 0;
           int pointAngle = thePlan.thePointAngle;
           float distance = 0.0;

       if(thePlan.thePointAngle < 90){

                  spinDegrees = error_multiplier * (pointAngle - 90.0);             //turn right (neg val)   AUTONOMOUS TURN LEFT
                  spinBot(sensor, spinDegrees);
              }
              else if(thePlan.thePointAngle > 90){
                  spinDegrees = error_multiplier * (pointAngle - 90.0);             //turn left (pos val) AUTONOMOUS TURN RIHGT
                  spinBot(sensor, spinDegrees);
              }
              //else spinDegrees 0. dont spin
              sprintf(destination, "%d     \r\n" , spinDegrees);
              uart_sendStr(destination);



              //The Move forward>>>>>>>> with bumps?
              distance = thePlan.theDistance - distance_subtractor;
              moveFowardlab8(sensor, distance ); //autonoMOUS MOVE



       //END AUTONOMOUS MOVE FORWARD
}


float IR_to_distance(int rawIR){
      float distance = 8926926.92 * pow(rawIR, -1.76);
      return distance;
  }




 void Clean_Data(const float unclean_arr[91], float clean_arr[91]){
      //OUTLIER REMOVAL
      float improved[91];
      float select_sort_arr[3];
        int i = 0;
        int j = 0;
        int k = 0;
        int windowSize = 4;


                 for(i=0; i<=90; i++)
                 {
                   if(i > 0 && i < 90){
                     if((fabsf(unclean_arr[i] - unclean_arr[i-1]) > 30 )
                     && (fabsf(unclean_arr[i] - unclean_arr[i+1]) > 30))
                     {
                       improved[i] =  (unclean_arr[i-1] + unclean_arr[i+1]) / 2.0;

                     }
                     else{
                       improved[i] = unclean_arr[i];
                     }
                   }
                   else{
                     improved[i] = unclean_arr[i];
                   }
                 }
                 //SLIDING WINDOW SMOOTHING
                 for(i=0; i <= 90 ; i++){


                   if((i <= 91 - windowSize) && (i > 0)){

                        select_sort_arr[0] = improved[i - 1];
                        select_sort_arr[1] = improved[i];
                        select_sort_arr[2] = improved[i + 1];

                       for(j = 0; j < 2; j++){
                           int min_index = j;
                           for( k = j + 1; k < 3; k++){
                               if(select_sort_arr[k] < select_sort_arr[min_index]){                      //TRI-MEDIAN SMOOTH w/ selection sort to preserve sharp edges(hw3 final thought)
                                   min_index = k;
                               }
                           }
                          float temp = select_sort_arr[j];
                          select_sort_arr[j] = select_sort_arr[min_index];              //SWAP
                          select_sort_arr[min_index] = temp;

                       }
                      clean_arr[i] = select_sort_arr[1];


                     //final_array[i] = (improved_sensor_array[i]+ improved_sensor_array[i+1] + improved_sensor_array[i+2] + improved_sensor_array[i+3]) / 4.0;    //QUAD MEAN SMOOTH

                   }
                   else{
                     clean_arr[i] = improved[i];

                   }
                   //sprintf(destination, "%d         %.1lf\r\n", currAngle, final_array[i] );
                   //uart_sendStr(destination);

                 }
                 //END CLEANED ARRAY


  }

 void moveFowardlab8(oi_t*sensor, int centimeters) {
     oi_update(sensor);
     int milimeters = centimeters * 10;
     double sum=0;
     oi_setWheels(100, 100); // move forward 200
     int rightbump = 0;
     int leftbump = 0;



     while (sum < milimeters) {
         oi_update(sensor);
         if( sensor -> bumpLeft){ //sensor -> cliffleft
                 moveBackward(sensor, 15);               //back 15cm
                 spinBot(sensor, -ninetyDegrees);       //turn right 90deg
                 miniMoveForward(sensor, 25);               //move forward 25cm
                 spinBot(sensor, ninetyDegrees);        //turn left 90deg

                 sum -= 150;                            //update the sum
                 oi_setWheels(100, 100);
                 leftbump = 1;
         }

         else if( sensor -> bumpRight){
                 moveBackward(sensor, 15);           //move back 15cm
                 spinBot(sensor, ninetyDegrees);     //turn left 90deg
                 miniMoveForward(sensor, 25);        //moveforward25cm
                 spinBot(sensor, -ninetyDegrees);   //turn right 90deg

                 sum -= 150;
                 oi_setWheels(100, 100);
                 rightbump = 1;

         }

         sum += sensor->distance;
     }
     oi_setWheels(0, 0); // stop

     if(rightbump == 1){
         spinBot(sensor, -ninetyDegrees);     //turn rihgt 90deg
         miniMoveForward(sensor, 25 - objects[thePlan.theIndex].linear_width);   //move to forward 25 - our raidalwidth which should be close
         }
     else if(leftbump == 1){
         spinBot(sensor, ninetyDegrees);     //turn left 90deg
         miniMoveForward(sensor, 25 - objects[thePlan.theIndex].linear_width);
     }

 }




#endif




float raw_adc_to_distance(int rawADC){
      float distance = 4888282.53 * pow(rawADC, -1.68);
      return distance;
  }
