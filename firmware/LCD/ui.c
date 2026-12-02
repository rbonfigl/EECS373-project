//UI Functionality: sets up different screen states seen throughout game
#include "lcd.h"

enum {
    GRID_SIZE = 8, //maze essentially 8x8 grid (not square but rectangular)

    MAZE_X = 0, //starting point on x axis (starts at leftmost and grows right)
    MAZE_Y = 129, //starting point on y, starts at ceiling and grows down 

    MAZE_WIDTH = 320,
    MAZE_HEIGHT = 351,

    WALL_THICKNESS = 2, //2pixel thickness for interior walls
    OUTER_WALL_THICKNESS = 3,//3px for exterior 

    //marble: 30x40
    MARBLE_FONT_SIZE = 5,
    MARBLE_WIDTH = 6 * MARBLE_FONT_SIZE,
    MARBLE_HEIGHT = 8 * MARBLE_FONT_SIZE
};


void screen_init(){
    ILI9488_Init();
    setRotation(0);   // portrait, 320 x 480
    fillScreen(ILI9488_WHITE);
}

void drawTitle(){ //draw marble maze menu screen 
    fillScreen(ILI9488_WHITE);
    fillRect(10, 30, 300, 80, ILI9488_BLACK);  // title box
    ILI9488_printText("Marble Maze", 28, 54, ILI9488_WHITE, ILI9488_BLACK, 4);

    fillRect(70, 300, 180, 70, ILI9488_DARKGREEN); // Play button
    ILI9488_printText("Play", 112, 319, ILI9488_WHITE, ILI9488_DARKGREEN, 4);
}

void modeSelection(){ //mode selection screen, user picks between manual or automatic 
    //3 modes: manual / autonomous / maze setup (where the user places the ball and the finish line sticker for an end location)
    fillScreen(ILI9488_WHITE);  // clear the previous screen

    fillRect(10, 30, 300, 100, ILI9488_BLACK);        
    ILI9488_printText("Mode", 112, 48, ILI9488_WHITE, ILI9488_BLACK, 4);
    ILI9488_printText("Selection", 52, 80, ILI9488_WHITE, ILI9488_BLACK, 4);

    fillRect(20, 160, 280, 70, ILI9488_DARKGREEN); //Manual (top)
    ILI9488_printText("Manual", 88, 179, ILI9488_WHITE, ILI9488_DARKGREEN, 4);

    fillRect(20, 260, 280, 70, ILI9488_NAVY);       //Autonomous (middle)
    ILI9488_printText("Autonomous", 40, 279, ILI9488_WHITE, ILI9488_NAVY, 4);

    fillRect(20, 360, 280, 70, ILI9488_MAROON);     //Maze Setup (bottom)
    ILI9488_printText("Maze Setup", 40, 379, ILI9488_WHITE, ILI9488_MAROON, 4);

}

//Pixy2 tracking coords: center of marble
void drawMarble(int centerX, int centerY)
{
    //Convert center coordinates into top-left of marble
    int16_t x = centerX - MARBLE_WIDTH / 2;
    int16_t y = centerY - MARBLE_HEIGHT / 2;

    //Define the allowable drawing region inside the outer walls
    int16_t minX = MAZE_X + OUTER_WALL_THICKNESS;
    int16_t minY = MAZE_Y + OUTER_WALL_THICKNESS;

    int16_t maxX = MAZE_X + MAZE_WIDTH
                   - OUTER_WALL_THICKNESS - MARBLE_WIDTH;

    int16_t maxY = MAZE_Y + MAZE_HEIGHT
                   - OUTER_WALL_THICKNESS - MARBLE_HEIGHT;

    //Prevent the marble from overlapping the outer maze walls
    if (x < minX) x = minX;
    if (x > maxX) x = maxX;

    if (y < minY) y = minY;
    if (y > maxY) y = maxY;

    //Draw marble (same bg color refuses to overwrite shapes with background rectangle)
    drawChar(x, y, 'o', ILI9488_GREEN, ILI9488_GREEN, MARBLE_FONT_SIZE);
}

void drawMaze(void){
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

    fillScreen(ILI9488_BLACK);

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
                fillRect(x0, y, (x1 - x0), thickness, ILI9488_WHITE);
            }
        }
    }
}


//manual maze drawing, with ball tracking:
void drawBall(int ball_xpos, int ball_ypos){
    drawMarble(ball_xpos, ball_ypos);
}
