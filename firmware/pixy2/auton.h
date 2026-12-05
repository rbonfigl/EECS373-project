#define AUTON_H

#include <stdint.h>
#include <stdbool.h>

bool stepper_angles(uint16_t pixyx,uint16_t pixyy, float *stepper_x, float *stepper_y);