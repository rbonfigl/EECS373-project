//UI Functionality: different screen states seen throughout game
#include <stdbool.h>

//prototypes:

void screen_init(); 
void drawTitle();
void modeSelection(); 
void drawMarble(int centerX, int centerY); 
void drawMaze(); 
bool mapPixyToScreen(int camX, int camY, float *screenX, float *screenY);
void updateMarble(bool detected, int camX, int camY);
bool pixy_grid_convert(int pixyx, int pixyy, int*row, int*col);
void display_level_screen(bool button_ready);
void display_end_screen(bool won);
