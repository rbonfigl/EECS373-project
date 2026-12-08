//UI Functionality: sets up different screen states seen throughout game
#include <stdbool.h> 
#include "lcd.h"
#include "ui.h"

struct coords {int x; int y;}; 

enum {
    GRID_SIZE = 8, //maze essentially 8x8 grid (not square but rectangular)

    MAZE_X = 0, //starting point on x axis (starts at leftmost and grows right)
    MAZE_Y = 129, //starting point on y, starts at ceiling and grows down 

    //lcd dimensions (pixels)
    MAZE_WIDTH = 320,
    MAZE_HEIGHT = 351,


    WALL_THICKNESS = 2, //2pixel thickness for interior walls
    OUTER_WALL_THICKNESS = 3,//3px for exterior 

    //marble: 30x40
    MARBLE_FONT_SIZE = 5,
    MARBLE_WIDTH = 6 * MARBLE_FONT_SIZE,
    MARBLE_HEIGHT = 8 * MARBLE_FONT_SIZE,

    //visible circle of the 'o' is only 25x25, with 2 blank font rows above it
    MARBLE_DIAMETER = 5 * MARBLE_FONT_SIZE,
    MARBLE_GLYPH_Y_OFFSET = 2 * MARBLE_FONT_SIZE,

    //distance from inner face of outer wall to marble center when touching it
    CENTER_INSET = 13,

    //screen positions matching the 4 measured calibration points (mapping pixy2 -> LCD)
    CENTER_MIN_X = MAZE_X + OUTER_WALL_THICKNESS + CENTER_INSET,
    CENTER_MAX_X = MAZE_X + MAZE_WIDTH - OUTER_WALL_THICKNESS - CENTER_INSET,
    CENTER_MIN_Y = MAZE_Y + OUTER_WALL_THICKNESS + CENTER_INSET,
    CENTER_MAX_Y = MAZE_Y + MAZE_HEIGHT - OUTER_WALL_THICKNESS - CENTER_INSET,

    MOVE_DEADBAND = 2 //px, ignore camera jitter smaller than this


};

//Pixy2 camera coordinates corresponding to maze corners (**corners of maze portrait orientation as drawn on screen)
static const struct coords CAM_MAZE_TOPLEFT = {239, 27};      //Replace with measured value
static const struct coords CAM_MAZE_TOPRIGHT = {230, 185};   //Replace with measured value
static const struct coords CAM_MAZE_BOTTOMLEFT = {62, 25};      //Replace with measured value
static const struct coords CAM_MAZE_BOTTOMRIGHT  = {61, 178};      //Replace with measured value

//low-pass filter + outlier settings
#define OUTLIER_MARGIN 0.15f //how far outside maze (fraction) before a reading is rejected
#define SMOOTHING      0.6f  //weight of newest sample, 1.0 = no smoothing

//camera -> maze transform (3x3 matrix stored row by row)
static float camToMaze[9];

static bool  marbleVisible = false;
static int   marbleX, marbleY; //center currently drawn on screen
static float filtX, filtY;     //smoothed position

static float grid_y = 8.0f/MAZE_HEIGHT; //Scaled grid sizes
static float grid_x = 8.0f/MAZE_WIDTH;

/*

verticalWalls[X][Y]
X: 0 = left, 8 = right
Y: 0 = top, 7 = bottom
 
horizontalWalls[Y][X]
Y: 0 = top, 8 = bottom
X: 0 = leftmost, 7 = rightrightmost

1 = wall, 0 = no wall

*/

//starting from the top left corner, going down
static const uint8_t verticalWalls[9][8] = {

    //left wall
    {1, 1, 1, 1, 1, 1, 1, 1},

    {0, 0, 0, 1, 1, 1, 1, 0},

    {0, 1, 1, 0, 1, 1, 0, 0},

    {1, 0, 0, 0, 0, 1, 1, 0},

    {1, 1, 1, 0, 0, 0, 0, 1},

    {0, 1, 0, 1, 0, 1, 1, 0},

    {1, 0, 0, 0, 0, 0, 0, 1},

    {0, 1, 1, 1, 1, 0, 1, 0},

    // right wall
    {1, 1, 1, 1, 1, 1, 1, 1}
};


//left to right growing down 
static const uint8_t horizontalWalls[9][8] = {

    //top wall
    {1, 1, 1, 1, 1, 1, 1, 1},

    {0, 1, 0, 0, 0, 0, 0, 0},

    {1, 0, 1, 0, 0, 1, 1, 0},

    {0, 1, 0, 1, 1, 1, 0, 0},

    {0, 0, 1, 1, 1, 0, 1, 0},

    {0, 0, 0, 1, 1, 1, 1, 0},

    {0, 1, 0, 1, 0, 0, 1, 0},

    {0, 0, 1, 0, 0, 1, 0, 1},

    //bottom wall
    {1, 1, 1, 1, 1, 1, 1, 1}

};

/*
 * Build the camera->maze transform from the four calibration points.
 * Step 1: find H mapping unit square (u,v) -> camera (x,y), with
 *         (0,0)=TL (1,0)=TR (1,1)=BR (0,1)=BL as seen on screen.
 * Step 2: invert it (the adjugate is enough, since scale cancels in the divide).
 * The 90 degree camera rotation is handled by the point pairing itself.
 */
static void calibrateMapping(void)
{
    float x0 = CAM_MAZE_TOPLEFT.x,     y0 = CAM_MAZE_TOPLEFT.y;
    float x1 = CAM_MAZE_TOPRIGHT.x,    y1 = CAM_MAZE_TOPRIGHT.y;
    float x2 = CAM_MAZE_BOTTOMRIGHT.x, y2 = CAM_MAZE_BOTTOMRIGHT.y;
    float x3 = CAM_MAZE_BOTTOMLEFT.x,  y3 = CAM_MAZE_BOTTOMLEFT.y;

    float dx1 = x1 - x2, dx2 = x3 - x2, dx3 = x0 - x1 + x2 - x3;
    float dy1 = y1 - y2, dy2 = y3 - y2, dy3 = y0 - y1 + y2 - y3;

    float den = dx1 * dy2 - dx2 * dy1;   //nonzero for any valid quadrilateral
    float g = (dx3 * dy2 - dx2 * dy3) / den;
    float h = (dx1 * dy3 - dx3 * dy1) / den;

    float a = x1 - x0 + g * x1, b = x3 - x0 + h * x3, c = x0;
    float d = y1 - y0 + g * y1, e = y3 - y0 + h * y3, f = y0;

    camToMaze[0] = e - f * h;     camToMaze[1] = c * h - b;     camToMaze[2] = b * f - c * e;
    camToMaze[3] = f * g - d;     camToMaze[4] = a - c * g;     camToMaze[5] = c * d - a * f;
    camToMaze[6] = d * h - e * g; camToMaze[7] = b * g - a * h; camToMaze[8] = a * e - b * d;
}

//convert a Pixy2 coordinate into the marble center on the LCD.
//Returns false if the point is too far outside the maze to be the marble.
bool mapPixyToScreen(int camX, int camY, float *screenX, float *screenY)
{
    const float *m = camToMaze;
    float w = m[6] * camX + m[7] * camY + m[8];
    if (w == 0.0f) return false;

    float u = (m[0] * camX + m[1] * camY + m[2]) / w;   //0 = left, 1 = right
    float v = (m[3] * camX + m[4] * camY + m[5]) / w;   //0 = top,  1 = bottom

    if (u < -OUTLIER_MARGIN || u > 1.0f + OUTLIER_MARGIN ||
        v < -OUTLIER_MARGIN || v > 1.0f + OUTLIER_MARGIN)
        return false;

    //small overshoot: pin to the wall
    if (u < 0.0f) u = 0.0f;
    if (u > 1.0f) u = 1.0f;
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;

    *screenX = CENTER_MIN_X + (1.0f - u) * (CENTER_MAX_X - CENTER_MIN_X);
    *screenY = CENTER_MIN_Y + (1.0f - v) * (CENTER_MAX_Y - CENTER_MIN_Y);
    return true;
}

//tells you if the drawn marble overlaps with any of the walls
static bool overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

//draws every wall segment within a specified region **faster than redrawing whole maze
static void drawWalls(int rx, int ry, int rw, int rh)
{
    //drawing vert. walls
    for (uint8_t i = 0; i <= GRID_SIZE; i++)
    {
        int16_t thickness = (i == 0 || i == GRID_SIZE) ? OUTER_WALL_THICKNESS: WALL_THICKNESS;
        //x cord. of drawn rect. (diff based on what type of wall)
        int16_t x;

        //if left outer wall
        if (i == 0)
        {
            x = MAZE_X;
        }
        //if right outer wall
        else if (i == GRID_SIZE)
        {
            x = MAZE_X + MAZE_WIDTH - thickness;
        }
        //if inner wall 
        else
        {
            //get the remainde
            x = MAZE_X + ((i * MAZE_WIDTH) / GRID_SIZE) - thickness / 2;
        }
        //Iterate through the 8 wall segments along this boundary
        for (uint8_t j = 0; j < GRID_SIZE; j++)
        {
            if (verticalWalls[i][j])//only draw if valid in grid 
            {
                //top and bottom locations for rectangle
                int16_t y0 = MAZE_Y + (j * MAZE_HEIGHT) / GRID_SIZE;
                int16_t y1 = MAZE_Y + ((j + 1) * MAZE_HEIGHT) / GRID_SIZE;

                //only repaint if segment touches the requested region
                if (overlap(x, y0, thickness, (y1 - y0), rx, ry, rw, rh))
                    fillRect(x, y0, thickness, (y1 - y0), ILI9488_WHITE);
            }
        }
    }

    //drawing hor. walls
    for (uint8_t i = 0; i <= GRID_SIZE; i++)
    {
        int16_t thickness = (i == 0 || i == GRID_SIZE) ? OUTER_WALL_THICKNESS : WALL_THICKNESS;

        //Calculate the Y coordinate of this boundary
        int16_t y;

        if (i == 0){
            y = MAZE_Y;
        }
        else if (i == GRID_SIZE){
            y = MAZE_Y + MAZE_HEIGHT - thickness;
        }
        else{
            y = MAZE_Y + (i * MAZE_HEIGHT) / GRID_SIZE - thickness / 2;
        }

        //Iterate through the 8 wall segments along this boundary
        for (uint8_t j = 0; j < GRID_SIZE; j++)
        {
            if (horizontalWalls[i][j])
            {
                int16_t x0 = MAZE_X + (j * MAZE_WIDTH) / GRID_SIZE;
                int16_t x1 = MAZE_X + ((j + 1) * MAZE_WIDTH) / GRID_SIZE;
                if (overlap(x0, y, (x1 - x0), thickness, rx, ry, rw, rh))
                    fillRect(x0, y, (x1 - x0), thickness, ILI9488_WHITE);
            }
        }
    }
}

void screen_init(){
    ILI9488_Init();
    setRotation(0);   //portrait, 320 x 480
    calibrateMapping(); //build camera to screen transform 
    fillScreen(ILI9488_WHITE);
}

void drawTitle(){ //draw marble maze menu screen 
    fillScreen(ILI9488_WHITE);
    fillRect(10, 30, 300, 80, ILI9488_BLACK);  // title box
    ILI9488_printText("Marble Maze", 28, 54, ILI9488_WHITE, ILI9488_BLACK, 4);

    fillRect(70, 300, 180, 70, ILI9488_DARKGREEN); // Play button
    ILI9488_printText("Play", 112, 319, ILI9488_WHITE, ILI9488_DARKGREEN, 4);
}

void modeSelection(){ //mode selection screen, user picks between manual or autonomous
    fillScreen(ILI9488_WHITE);  // clear the previous screen

    fillRect(10, 30, 300, 100, ILI9488_BLACK);        
    ILI9488_printText("Mode", 112, 48, ILI9488_WHITE, ILI9488_BLACK, 4);
    ILI9488_printText("Selection", 52, 80, ILI9488_WHITE, ILI9488_BLACK, 4);

    fillRect(20, 160, 280, 70, ILI9488_DARKGREEN); //Manual (top)
    ILI9488_printText("Manual", 88, 179, ILI9488_WHITE, ILI9488_DARKGREEN, 4);

    fillRect(20, 260, 280, 70, ILI9488_NAVY);       //Autonomous (middle)
    ILI9488_printText("Autonomous", 40, 279, ILI9488_WHITE, ILI9488_NAVY, 4);

    ILI9488_printText("B2: Next", 112, 449, ILI9488_BLACK, ILI9488_WHITE, 2);

}

//Pixy2 tracking coords: center of marble
void drawMarble(int centerX, int centerY)
{
    //Convert center coordinates into top-left of marble (used for driver call)
    int16_t x = centerX - MARBLE_DIAMETER / 2;
    int16_t y = centerY - MARBLE_DIAMETER / 2;

    //Define allowable drawing region
    int16_t minX = MAZE_X + OUTER_WALL_THICKNESS;
    int16_t minY = MAZE_Y + OUTER_WALL_THICKNESS;

    int16_t maxX = MAZE_X + MAZE_WIDTH
                   - OUTER_WALL_THICKNESS - MARBLE_DIAMETER;

    int16_t maxY = MAZE_Y + MAZE_HEIGHT
                   - OUTER_WALL_THICKNESS - MARBLE_DIAMETER;

    //Prevent marble from overlapping the outer maze walls
    if (x < minX) x = minX;
    if (x > maxX) x = maxX;

    if (y < minY) y = minY;
    if (y > maxY) y = maxY;

    //Draw marble (same bg color doesnt overwrite shapes with background rectangle)
    drawChar(x, y - MARBLE_GLYPH_Y_OFFSET, 'o', ILI9488_GREEN, ILI9488_GREEN, MARBLE_FONT_SIZE);
}


//Erase the marble and repair any wall it was covering
//**redrawing entire maze way too slow
static void eraseMarble(int centerX, int centerY)
{
    int x = centerX - MARBLE_DIAMETER / 2;
    int y = centerY - MARBLE_DIAMETER / 2;

    fillRect(x, y, MARBLE_DIAMETER, MARBLE_DIAMETER, ILI9488_BLACK);
    drawWalls(x, y, MARBLE_DIAMETER, MARBLE_DIAMETER);
}

//draw new marble position from pixy2
void updateMarble(bool detected, int camX, int camY)
{
    float sx, sy;

    //on a missed or defective frame, leave the marble where it was
    if (!detected || !mapPixyToScreen(camX, camY, &sx, &sy)) return;

    if (!marbleVisible) { filtX = sx; filtY = sy; }
    else {
        filtX += SMOOTHING * (sx - filtX);
        filtY += SMOOTHING * (sy - filtY);
    }

    int newX = (int)(filtX + 0.5f);
    int newY = (int)(filtY + 0.5f);

    if (marbleVisible) {
        int dx = newX - marbleX, dy = newY - marbleY;
        if (dx < MOVE_DEADBAND && dx > -MOVE_DEADBAND &&
            dy < MOVE_DEADBAND && dy > -MOVE_DEADBAND)
            return;
        eraseMarble(marbleX, marbleY);
    }

    drawMarble(newX, newY);
    marbleX = newX;
    marbleY = newY;
    marbleVisible = true;
}

void draw_end(void){
    int row = 5;
    int col = 1;

    int x = MAZE_X + (col * MAZE_WIDTH) / GRID_SIZE;
    int y = MAZE_Y + (row * MAZE_HEIGHT) / GRID_SIZE;

    int width = MAZE_WIDTH / GRID_SIZE;
    int height = MAZE_HEIGHT / GRID_SIZE;

    fillRect(x, y, width, height, ILI9488_RED);
}

void drawMaze(void){
    fillScreen(ILI9488_BLACK);
    draw_end();
    drawWalls(MAZE_X, MAZE_Y, MAZE_WIDTH, MAZE_HEIGHT);
    marbleVisible = false; //fresh screen, nothing to erase yet
}

bool pixy_grid_convert(int pixyx, int pixyy, int *row, int *col){
    static float MoE = 0.05f;
    float scaled_x;
    float scaled_y;

    if (mapPixyToScreen(pixyx,pixyy,&scaled_x,&scaled_y) != 1){
        return false;
    }

    //coordinates of ball in terms of the grid
    float y_coord = ((scaled_y - MAZE_Y) * grid_y);
    float x_coord = ((scaled_x - MAZE_X) * grid_x);

    if ((x_coord < 0.0f || x_coord >= GRID_SIZE) || (y_coord < 0.0f || y_coord >= GRID_SIZE)){
        return false;
    }

    //where ball is relative to the grid 
    float grid_loc_x = x_coord - (int)x_coord;
    float grid_loc_y = y_coord - (int)y_coord;

     if ((grid_loc_x < MoE) || (grid_loc_x > (1.0f - MoE)) || (grid_loc_y < MoE) || (grid_loc_y > (1.0f - MoE))){
        return false;
    }

    *row = 7 - (int)y_coord;
    *col = (int)x_coord;


    if ((*row < 0 || *row >= GRID_SIZE) || (*col < 0 || *col >= GRID_SIZE)){ //prbly won't happen, but just in case
        return false;
    }
    return true; 

}

//Leveling screen: the user manually positions the maze before each game.
void display_level_screen(bool button_ready){
    fillScreen(ILI9488_WHITE);

    fillRect(10, 30, 300, 80, ILI9488_BLACK);
    ILI9488_printText("Level Maze", 40, 54, ILI9488_WHITE, ILI9488_BLACK, 4);

    ILI9488_printText("Please hold IMU level.", 28, 155, ILI9488_BLACK, ILI9488_WHITE, 2);
    ILI9488_printText("Relevel maze by hand", 40, 195, ILI9488_BLACK, ILI9488_WHITE, 2);
    ILI9488_printText("if necessary.", 82, 219, ILI9488_BLACK, ILI9488_WHITE, 2);
    ILI9488_printText("Confirm when level.", 46, 255, ILI9488_BLACK, ILI9488_WHITE, 2);

    fillRect(20, 300, 280, 70, ILI9488_DARKGREEN);
    ILI9488_printText("Level & Start", 43, 323, ILI9488_WHITE, ILI9488_DARKGREEN, 3);
    ILI9488_printText("B3", 148, 385, ILI9488_BLACK, ILI9488_WHITE, 2);

    if (!button_ready){
        ILI9488_printText("B3 not configured", 58, 430, ILI9488_RED, ILI9488_WHITE, 2);
    }
}

//Both end screens return to the title screen; every game requires leveling.
void display_end_screen(bool won){
    fillScreen(ILI9488_WHITE);

    if (won){
        ILI9488_printText("YOU WIN!", 40, 75, ILI9488_DARKGREEN, ILI9488_WHITE, 5);
    }
    else{
        ILI9488_printText("YOU LOSE...", 28, 75, ILI9488_RED, ILI9488_WHITE, 4);
    }

    fillRect(20, 320, 280, 70, ILI9488_NAVY);
    ILI9488_printText("Main Menu", 52, 339, ILI9488_WHITE, ILI9488_NAVY, 4);
    ILI9488_printText("B2", 148, 400, ILI9488_BLACK, ILI9488_WHITE, 2);
}
