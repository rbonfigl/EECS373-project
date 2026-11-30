//UI Functionality: sets up different screen states seen throughout game
#include "lcd.h"

void screen_init(){
    ILI9488_Init();
    setRotation(3);   // landscape, 480 x 320
    fillScreen(ILI9488_WHITE);
}

void drawTitle(){ //draw marble maze menu screen 
    fillRect(40, 30, 400, 80, ILI9488_BLACK);  // title box
    ILI9488_printText("Marble Maze", 108, 54, ILI9488_WHITE, ILI9488_BLACK, 4);

    fillRect(150, 200, 180, 70, ILI9488_DARKGREEN); // Play button
    ILI9488_printText("Play", 192, 219, ILI9488_WHITE, ILI9488_DARKGREEN, 4);
}

void modeSelection(){ //mode selection screen, user picks between manual or automatic 
    //3 modes: manual / autonomous / maze setup (where the user places the ball and the finish line sticker for an end location)
    fillRect(40, 30, 400, 80, ILI9488_BLACK);  // title box

}

