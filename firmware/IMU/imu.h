#ifndef IMU_H
#define IMU_H

#include <stdint.h>
#include <stdbool.h>

bool write_reg(uint8_t reg, uint8_t val);
bool read_reg(uint8_t reg, uint8_t *data, uint8_t amount);

#endif