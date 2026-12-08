#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_i2c.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>
#include "ui.h"

//autonomous mode: intended to enable automatic marble traversal from dynamic start to static finish
//uses grid approach, indexing the next movement to be made at each step of the maze 

//current problem: not tracking maze incline so we don't know how to re-level the maze when making each decision 
//so we could make a decision to tilt right, but the maze is already all the way left and that decision is going to be ineffective because stepping the motor right will simply level the maze 
//ideally: re-level maze before each decision autonomously

//tracking the movements to be made
typedef enum {
    fwd,
    bck,
    lft,
    rgt,
    end
} directions;

int row;
int col;
//storing next step at each grid index
static const directions array[8][8] = {
{fwd,rgt,rgt,rgt,rgt,rgt,rgt,fwd},
{rgt,fwd,bck,fwd,fwd,lft,fwd,lft},
{fwd,rgt,bck,fwd,lft,bck,rgt,fwd},
{rgt,fwd,lft,fwd,fwd,bck,lft,lft},
{fwd,lft,bck,fwd,fwd,fwd,lft,lft},
{fwd,rgt,lft,lft,lft,lft,bck,lft},
{fwd,lft,end,lft,lft,rgt,fwd,bck},
{rgt,rgt,rgt,rgt,rgt,bck,rgt,bck}
};

bool stepper_angles(uint16_t pixyx, uint16_t pixyy,
                    float *stepper_x, float *stepper_y){

    if(!pixy_grid_convert(pixyx, pixyy, &row, &col)){
        return false;
    }

    if(row < 0 || row >= 8 || col < 0 || col >= 8){
        return false;
    }

    directions dir = array[7 - col][row];


    if(dir == fwd){
        *stepper_x = -35.0f;
        *stepper_y = 0.0f;
    }
    else if(dir == bck){
        *stepper_x = 35.0f;
        *stepper_y = 0.0f;
    }
    else if(dir == rgt){
        *stepper_x = 0.0f;
        *stepper_y = -45.0f;
    }
    else if(dir == lft){
        *stepper_x = 0.0f;
        *stepper_y = 45.0f;
    }
    else if(dir == end){
        *stepper_x = 0.0f;
        *stepper_y = 0.0f;
    }
    else{
        return false;
    }

    return true;
}