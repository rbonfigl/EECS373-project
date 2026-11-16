#include "cybsp.h"
#include "cy_utils.h"
#include "xmc4_gpio.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>

#define XPORT XMC_GPIO_PORT1
#define XSTEP 0
#define XDIR  1
#define MAX_ANGLE 45.0f //need to test
#define STEPS_PER_ANGLE 1.0f //need to test

static int32_t current_x;
static int32_t target_x;

void stepper_init(void){

    current_x = 0;
    target_x = 0;

    XMC_GPIO_SetOutputLow(XPORT, XSTEP);
    XMC_GPIO_SetOutputLow(XPORT, XDIR);
}

void stepper_set_x(float angle){
    if(angle > MAX_ANGLE){
        angle = MAX_ANGLE;
    }
    else if(angle < -MAX_ANGLE){
        angle = -MAX_ANGLE;
    }

    target_x = angle * STEPS_PER_ANGLE;
}


void stepper_move_x(void){
    if(target_x == current_x){
        return;
    }
    //determine direction
    int direction;
    if(target_x > current_x){
        XMC_GPIO_SetOutputHigh(XPORT, XDIR);
        direction = 1;
    }
    else{
        XMC_GPIO_SetOutputLow(XPORT, XDIR);
        direction = -1;
    }
    XMC_DelayUs(5);

    XMC_GPIO_SetOutputHigh(XPORT, XSTEP);
    XMC_DelayUs(1);
    XMC_GPIO_SetOutputLow(XPORT, XSTEP);

    current_x += direction;
}

