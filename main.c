#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_gpio.h"
#include "xmc_spi.h"

#include "imu.h"
#include "firmware/LCD/ui.h"
#include "stepper.h"
#include "pixy2.h"
#include "lcd.h"
#include "speaker.h"
#include "xmc_ccu4.h"


#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

//Game Constants
#define GAME_DURATION_MS        60000U
#define SYSTICK_FREQ            1000U

//LCD Dimensions
#define SCREEN_WIDTH            480
#define SCREEN_HEIGHT           320
#define SCREEN_ROTATION         3
#define TIMER_HEIGHT            50

//Virtual Maze Dimensions
#define MAZE_X                  0
#define MAZE_Y                  0
#define MAZE_WIDTH              0
#define MAZE_HEIGHT             0
#define BALL_RADIUS             0

//Goal Constants
#define GOAL_X                  0
#define GOAL_Y                  0
#define GOAL_TOLERANCE          0

//Update Intervals (ms)
#define IMU_INTERVAL            10U
#define STEPPER_INTERVAL        5U
#define PIXY_INTERVAL           40U
#define LCD_INTERVAL            100U
#define BUTTON_DEBOUNCE         50U

//IMU Constants
#define FILTER_PREVIOUS         0.8f
#define FILTER_CURRENT          0.2f
#define IMU_DEADBAND            1.0f
#define IMU_CHIP_ID 0x00

//Game Colors
#define BACKGROUND_COLOR        ILI9488_WHITE
#define TEXT_COLOR              ILI9488_BLACK
#define WALL_COLOR              ILI9488_BLACK
#define BALL_COLOR              ILI9488_BLUE
#define GOAL_COLOR              ILI9488_DARKGREEN
#define BUTTON_COLOR            ILI9488_NAVY
#define SELECTED_COLOR          ILI9488_DARKGREEN
#define DISABLED_COLOR          ILI9488_DARKGREY
#define WIN_COLOR               ILI9488_DARKGREEN
#define LOSE_COLOR              ILI9488_RED

//Button Constants
#define BUTTON_PORT             XMC_GPIO_PORT15
#define BUTTON1_PIN             13U
#define BUTTON2_PIN             12U

//gameState Set
enum gameState{
    MAIN_MENU,
    PLAYING,
    WIN,
    LOSE
};

//Game Variables
enum gameState gameState = MAIN_MENU;
bool autonomous_mode = false;

//Timing Variables
volatile uint32_t system_ms = 0;
uint32_t game_start = 0;
uint32_t last_imu = 0;
uint32_t last_step = 0;
uint32_t last_pixy = 0;
uint32_t last_lcd = 0;
uint32_t remaining_seconds = 60;

//IMU Variables
float roll = 0.0f;
float pitch = 0.0f;
float filtered_roll = 0.0f;
float filtered_pitch = 0.0f;
float last_roll = 0.0f;
float last_pitch = 0.0f;

//Pixy2 Variables
uint16_t pixyx = 0;
uint16_t pixyy = 0;
bool ball_detected = false;

//UART Debugging
int _write(int file, char *ptr, int len){
    (void)file;

    for (int i = 0; i < len; i++){
        if (ptr[i] == '\n'){
            XMC_UART_CH_Transmit(CYBSP_DEBUG_UART_HW, '\r');
        }

        XMC_UART_CH_Transmit(CYBSP_DEBUG_UART_HW, ptr[i]);
    }

    return len;
}

//SysTick Handler
void SysTick_Handler(void){
    system_ms++;
}
void CCU40_1_IRQHandler(void){

    XMC_CCU4_SLICE_ClearEvent(
        CCU40_CC41,
        XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH
    );

    speaker_isr();
}

void init_buttons(void){
    XMC_GPIO_SetMode(BUTTON_PORT, BUTTON1_PIN, XMC_GPIO_MODE_INPUT_TRISTATE);
    XMC_GPIO_SetMode(BUTTON_PORT, BUTTON2_PIN, XMC_GPIO_MODE_INPUT_TRISTATE);

    XMC_GPIO_EnableDigitalInput(BUTTON_PORT, BUTTON1_PIN);
    XMC_GPIO_EnableDigitalInput(BUTTON_PORT, BUTTON2_PIN);
}  

bool button_pressed(uint8_t button){
    if (button == 1){
        return XMC_GPIO_GetInput(BUTTON_PORT, BUTTON1_PIN) == 0;
    }
    else{
        return XMC_GPIO_GetInput(BUTTON_PORT, BUTTON2_PIN) == 0;
    }
}

void display_main_menu(void){
    uint16_t manual_color = autonomous_mode ? DISABLED_COLOR : SELECTED_COLOR;
    uint16_t auto_color = autonomous_mode ? SELECTED_COLOR : DISABLED_COLOR;

    fillScreen(BACKGROUND_COLOR);

    //Game Title
    fillRect(40, 20, 400, 65, TEXT_COLOR);
    ILI9488_printText("Marble Maze", 108, 36, BACKGROUND_COLOR, TEXT_COLOR, 4);

    //Manual Mode
    fillRect(25, 110, 205, 65, manual_color);
    ILI9488_printText("Manual", 74, 130, BACKGROUND_COLOR, manual_color, 3);

    //Autonomous Mode
    fillRect(250, 110, 205, 65, auto_color);
    ILI9488_printText("Autonomous", 263, 130, BACKGROUND_COLOR, auto_color, 3);

    //Start Button
    fillRect(150, 195, 180, 60, BUTTON_COLOR);
    ILI9488_printText("START", 180, 209, BACKGROUND_COLOR, BUTTON_COLOR, 4);

    //Button Instructions
    ILI9488_printText("B1: Change mode", 150, 270, TEXT_COLOR, BACKGROUND_COLOR, 2);
    ILI9488_printText("B2: Start game", 156, 293, TEXT_COLOR, BACKGROUND_COLOR, 2);
}

void display_maze(void){
    //IMPLEMENT VIRTUAL MAZE DESIGN
}

void display_timer(void){
    char timer_text[6];

    timer_text[0] = '0';
    timer_text[1] = '0' + remaining_seconds / 60;
    timer_text[2] = ':';
    timer_text[3] = '0' + (remaining_seconds % 60) / 10;
    timer_text[4] = '0' + remaining_seconds % 10;
    timer_text[5] = '\0';

    fillRect(0, 0, SCREEN_WIDTH, TIMER_HEIGHT, BACKGROUND_COLOR);

    ILI9488_printText(timer_text, 180, 9, TEXT_COLOR, BACKGROUND_COLOR, 4);
}

void update_timer(void){
    uint32_t elapsed = system_ms - game_start;
    uint32_t seconds;

    if (elapsed >= GAME_DURATION_MS){
        seconds = 0;
    } else{
        seconds = (GAME_DURATION_MS - elapsed + 999U) / 1000U;
    }

    if (seconds != remaining_seconds){
        remaining_seconds = seconds;
        display_timer();
    }
}

void manual_control(void){
    uint32_t current_systick = system_ms;

    if (current_systick - last_imu >= IMU_INTERVAL){
        if (read_roll_pitch(&roll, &pitch)){

            filtered_roll = (FILTER_PREVIOUS * filtered_roll) + (FILTER_CURRENT * roll);
            filtered_pitch = (FILTER_PREVIOUS * filtered_pitch) + (FILTER_CURRENT * pitch);

            if (fabsf(filtered_roll - last_roll) > IMU_DEADBAND){
                last_roll = filtered_roll;
                stepper_set_x(filtered_roll);
            }
            if (fabsf(filtered_pitch - last_pitch) > IMU_DEADBAND){
                last_pitch = filtered_pitch;
                stepper_set_y(filtered_pitch);
            }
        }
        last_imu = current_systick;
    }

    if (current_systick - last_step >= STEPPER_INTERVAL){
        stepper_move_y();
        stepper_move_x();
        last_step = current_systick;
    }
}

/*

IMPLEMENT AUTONOMOUS MAZE-SOLVING FUNCTION(S)

*/

void check_win_lose(void){
    //Lose Condition
    if (system_ms - game_start >= GAME_DURATION_MS){
        gameState = LOSE;
        return;
    }

    //Win Condition
    //CHECK IF MARBLE HAS REACHED HOLE
}

void display_end_screen(void){
    fillScreen(BACKGROUND_COLOR);

    //Game Result
    if (gameState == WIN){
        ILI9488_printText("YOU WIN!", 120, 75, WIN_COLOR, BACKGROUND_COLOR, 5);
    } else if (gameState == LOSE){
        ILI9488_printText("YOU LOSE...", 75, 75, LOSE_COLOR, BACKGROUND_COLOR, 5);
    }

    //Try Again Button
    fillRect(25, 190, 205, 65, SELECTED_COLOR);
    ILI9488_printText("Try Again", 46, 210, BACKGROUND_COLOR, SELECTED_COLOR, 3);

    //Main Menu Button
    fillRect(250, 190, 205, 65, BUTTON_COLOR);
    ILI9488_printText("Main Menu", 271, 210, BACKGROUND_COLOR, BUTTON_COLOR, 3);

    //Button Instructions
    ILI9488_printText("B1", 115, 275, TEXT_COLOR, BACKGROUND_COLOR, 2);
    ILI9488_printText("B2", 340, 275, TEXT_COLOR, BACKGROUND_COLOR, 2);
}

void start_game(void){
    //Reset Timer
    remaining_seconds = GAME_DURATION_MS / 1000U;

    //Reset IMU Filter and Deadband
    filtered_roll = 0.0f;
    filtered_pitch = 0.0f;
    last_roll = 0.0f;
    last_pitch = 0.0f;

    //Reset Motor Targets
    stepper_set_x(0.0f);
    stepper_set_y(0.0f);

    //Reset Ball Detection
    ball_detected = false;

    //Initialize Gameplay Screen
    fillScreen(BACKGROUND_COLOR);
    display_maze();
    display_timer();
    speaker_start();

    //Reset Timing Variables
    game_start = system_ms;
    last_imu = game_start;
    last_step = game_start;
    last_pixy = game_start;

    gameState = PLAYING;
}

int main(void){
    
    cy_rslt_t result = cybsp_init();
    if (result != CY_RSLT_SUCCESS){
        CY_ASSERT(0);
    }
    if (SysTick_Config(SystemCoreClock / SYSTICK_FREQ) != 0){
        CY_ASSERT(0);
    }

    NVIC_SetPriority(CCU40_1_IRQn,10);
    NVIC_ClearPendingIRQ(CCU40_1_IRQn);
    NVIC_EnableIRQ(CCU40_1_IRQn);
    NVIC_SetPriority(SysTick_IRQn,5);

    __enable_irq();

    XMC_Delay(1200);

    

    
    /*SCREEN TEST CODE */

    screen_init(); 
    drawTitle();
    XMC_Delay(100);
    modeSelection();
    XMC_Delay(100); 
    drawMaze(); 
    

    /*SCREEN TEST CODE END */

    XMC_Delay(100);

    read_roll_pitch(&roll, &pitch);
    float filtered_roll = roll;
    float filtered_pitch = pitch;
    
    float last_roll = 0;
    float last_pitch = 0;

    stepper_init();
    IMU_Init();
    XMC_Delay(100);
    //Display Main Menu
    display_main_menu();

    while (1){
        
        bool b1 = button_pressed(1);
        bool b2 = button_pressed(2);

        switch (gameState){

            case MAIN_MENU:

                if (b1){
                    autonomous_mode = !autonomous_mode;
                    display_main_menu();
                }
                else if (b2 && !autonomous_mode){
                    start_game();
                }
                break;

            case PLAYING:
                //update_timer();               THIS IS CAUSING SOMETHING TO GET STUCK
                check_win_lose();

                if (gameState == PLAYING){
                    if (!autonomous_mode){
                        manual_control();
                    }
                    //Pixy2 Marble Tracking
                    // if (system_ms - last_pixy >= PIXY_INTERVAL){
                    //     ball_detected = get_blocks(&pixyx, &pixyy);
                    //     last_pixy = system_ms;
                    // }                        THIS IS GETTING STUCK ON A STATUS FLAG FOR THE PIXY
                    
                    check_win_lose();
                }
                if (gameState == WIN || gameState == LOSE){
                    speaker_stop();
                    stepper_set_x(0.0f);
                    stepper_set_y(0.0f);
                    display_end_screen();
                }
                break;

            case WIN:
            case LOSE:

                if (b1){
                    start_game();
                }
                else if (b2){
                    gameState = MAIN_MENU;
                    display_main_menu();
                }
                break;
        }

        //Level motors
        if (gameState != PLAYING){
            if (system_ms - last_step >= STEPPER_INTERVAL){
                stepper_move_y();
                stepper_move_x();
                last_step = system_ms;
            }
        }
    }
}

