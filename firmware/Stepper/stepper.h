#ifndef STEPPER_H
#define STEPPER_H

void stepper_init(void);
void stepper_set_x(float angle);
void stepper_move_x(void);
void stepper_set_y(float angle);
void stepper_move_y(void);
void stepper_save_level(void);
void stepper_level(void);


#endif