#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_i2c.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    fwd,
    bck,
    lft,
    rgt,
    end
} directions;

uint16_t pixyx;
uint16_t pixyy;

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

int column_calc(uint16_t *pixyy){
    return unsigned(int)
}

int row_calc(uint16_t *pixyx){}




