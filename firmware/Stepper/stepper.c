#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>

void stepper_move_test(){
    for(int i = 0; i < 200; i++){
        XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT1, 0);
        XMC_DelayUs(5000);
        XMC_GPIO_SetOutputLow(XMC_GPIO_PORT1, 0);
        XMC_DelayUs(5000);
    }
}