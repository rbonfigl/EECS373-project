#include "cybsp.h"
#include "cy_utils.h"
#include "xmc4_gpio.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>

#define PORT XMC_GPIO_PORT1
#define XSTEP 0
#define XDIR  1
#define YSTEP 8
#define YDIR 10
#define MAX_ANGLE_X 65.0f //need to test
#define MAX_ANGLE_Y 75.0f
#define STEPS_PER_ANGLE_ROLL 1.5f //need to test
#define STEPS_PER_ANGLE_PITCH 1.5f //need to test

static int32_t current_x;
static int32_t target_x;
static int32_t current_y;
static int32_t target_y;

//current orientation of maze is assumed angle 0 for motor
void stepper_init(void){

    current_x = 0;
    target_x = 0;
    current_y = 0;
    target_y = 0;

    XMC_GPIO_SetOutputLow(PORT, XSTEP);
    XMC_GPIO_SetOutputLow(PORT, XDIR);

    XMC_GPIO_SetOutputLow(PORT, YSTEP);
    XMC_GPIO_SetOutputLow(PORT, YDIR);
}

void stepper_set_x(float angle){
    if(angle > MAX_ANGLE_X){
        angle = MAX_ANGLE_X;
    }
    else if(angle < -MAX_ANGLE_X){
        angle = -MAX_ANGLE_X;
    }

    target_x = -angle * STEPS_PER_ANGLE_ROLL;
}


void stepper_move_x(void){
    if(target_x == current_x){
        return;
    }
    //determine direction
    int direction;
    if(target_x > current_x){
        XMC_GPIO_SetOutputHigh(PORT, XDIR);
        direction = 1;
    }
    else{
        XMC_GPIO_SetOutputLow(PORT, XDIR);
        direction = -1;
    }
    XMC_DelayUs(5);

    XMC_GPIO_SetOutputHigh(PORT, XSTEP);
    XMC_DelayUs(5);
    XMC_GPIO_SetOutputLow(PORT, XSTEP);

    current_x += direction;
}

void stepper_set_y(float angle){
    if(angle > MAX_ANGLE_Y){
        angle = MAX_ANGLE_Y;
    }
    else if(angle < -MAX_ANGLE_Y){
        angle = -MAX_ANGLE_Y;
    }

    target_y = -angle * STEPS_PER_ANGLE_PITCH;
}


void stepper_move_y(void){
    if(target_y == current_y){
        return;
    }
    //determine direction
    int direction;
    if(target_y > current_y){
        XMC_GPIO_SetOutputLow(PORT, YDIR);
        direction = 1;
    }
    else{
        XMC_GPIO_SetOutputHigh(PORT, YDIR);
        direction = -1;
    }
    XMC_DelayUs(5);

    XMC_GPIO_SetOutputHigh(PORT, YSTEP);
    XMC_DelayUs(5);
    XMC_GPIO_SetOutputLow(PORT, YSTEP);

    current_y += direction;
}

//The motors can be moved by hand without generating any tracked steps.
//Once physically level, establish that position as the new software origin.
void stepper_save_level(void){
    current_x = 0;
    target_x = 0;
    current_y = 0;
    target_y = 0;
}

void stepper_level(void){
    stepper_set_x(0.0f);
    stepper_set_y(0.0f);
}
