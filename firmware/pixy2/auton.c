#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_i2c.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>
#include "ui.h"

typedef enum {
    fwd,
    bck,
    lft,
    rgt,
    end
} directions;

int row;
int col;

static const directions array[8][8] = {
{fwd,rgt,rgt,rgt,rgt,rgt,rgt,fwd},
{rgt,fwd,bck,fwd,rgt,fwd,fwd,lft},
{fwd,rgt,bck,fwd,lft,bck,rgt,fwd},
{rgt,fwd,lft,fwd,fwd,bck,lft,lft},
{fwd,lft,bck,fwd,fwd,fwd,lft,lft},
{fwd,fwd,lft,lft,fwd,lft,bck,lft},
{fwd,lft,end,lft,lft,fwd,lft,fwd},
{rgt,rgt,rgt,rgt,rgt,rgt,rgt,bck}
};

bool stepper_angles(uint16_t pixyx,uint16_t pixyy, float *stepper_x, float *stepper_y){
    if (!pixy_grid_convert(pixyx,pixyy, &row, &col)){
        return false;
    }
    if (array[row][col] == fwd){
        *stepper_x = 15.0f;
        *stepper_y = 0.0f;

    }
    else if (array[row][col] == bck){
        *stepper_x = -15.0f;
        *stepper_y = 0;
        
    }
    else if (array[row][col] == rgt){
        *stepper_x = 0.0f;
        *stepper_y = -15.0f;
        
    }
    else if (array[row][col] == lft){
        *stepper_x = 0.0f;
        *stepper_y = 15.0f;
        
    }
    else if (array[row][col] == end){
        *stepper_x = 0.0f;
        *stepper_y = 0.0f;
        
    }
    return true;
}