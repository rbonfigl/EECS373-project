#ifndef AUTONOMOUS_H
#define AUTONOMOUS_H

#include <stdbool.h>

void autonomous_init(void);
void autonomous_update(int ball_x, int ball_y);
bool autonomous_finished(void);

#endif