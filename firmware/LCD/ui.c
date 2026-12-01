//UI Functionality: sets up different screen states seen throughout game
#include "lcd.h"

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

void drawCircle(){ //testing drawing a circle by simply drawing the character O 
    fillScreen(ILI9488_WHITE);  // clear the previous screen
    
    //color and background the same color makes it a circle? 
    drawChar(145, 220, 'o', ILI9488_GREEN, ILI9488_BLACK, 5); 

}

//manual maze drawing, with ball tracking:
void mazeGameplay(int ball_xpos, int ball_ypos){
//scale: 1.45 pixels / mm
//Screen region dedicated to show maze: 320 x 351



}
