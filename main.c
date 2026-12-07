#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_gpio.h"
#include "xmc_spi.h"

#include "imu.h"
#include "firmware/LCD/ui.h"
#include "stepper.h"
#include "pixy2.h"
#include "auton.h"
#include "lcd.h"
#include "speaker.h"
#include "xmc_ccu4.h"


#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

//Game Constants
#define GAME_DURATION_MS        30000U
#define SYSTICK_FREQ            1000U

//Portrait LCD Dimensions
#define SCREEN_WIDTH            320
#define SCREEN_HEIGHT           480

//Goal Constants
#define GOAL_ROW                2
#define GOAL_COL                1

//Update Intervals (ms)
#define IMU_INTERVAL            10U
#define STEPPER_INTERVAL        5U
#define PIXY_INTERVAL           20U
#define LCD_INTERVAL            100U
#define BUTTON_DEBOUNCE         50U
#define AUTON_INTERVAL          20U

//IMU Constants
#define FILTER_PREVIOUS         0.8f
#define FILTER_CURRENT          0.2f
#define IMU_DEADBAND            1.0f
#define IMU_CHIP_ID 0x00
#define LEVEL_INTERVAL 15U

//Button Constants
#define BUTTON_PORT             XMC_GPIO_PORT15
#define BUTTON1_PIN             13U
#define BUTTON2_PIN             12U

//gameState Set
enum gameState{
    MAIN_MENU,
    PLAYING,
    WIN,
    LOSE,
    MODE_SELECTION
};

enum gameMode{
    MANUAL_MODE,
    AUTONOMOUS_MODE,
    MAZE_SETUP_MODE
};

//Game Variables
enum gameState gameState = MAIN_MENU;
enum gameMode selected_mode = MANUAL_MODE;

//Timing Variables
volatile uint32_t system_ms = 0;
uint32_t game_start = 0;
uint32_t last_imu = 0;
uint32_t last_step = 0;
uint32_t last_pixy = 0;
uint32_t last_lcd = 0;
uint32_t last_auton = 0;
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
    static bool previous[2] = {false, false};
    static bool stable[2] = {false, false};
    static uint32_t last_change[2] = {0, 0};

    uint8_t i = button - 1;
    uint8_t pin = (button == 1) ? BUTTON1_PIN : BUTTON2_PIN;

    bool pressed = XMC_GPIO_GetInput(BUTTON_PORT, pin) == 0;

    if (pressed != previous[i]){
        previous[i] = pressed;
        last_change[i] = system_ms;
    }

    if (system_ms - last_change[i] >= BUTTON_DEBOUNCE){
        if (pressed != stable[i]){
            stable[i] = pressed;
            return pressed;
        }
    }
    return false;
}

//Use the existing UI screen and draw selection indicators in the side margin.
void display_mode_selection(void){
    for (int i = 0; i < 3; i++){
        fillRect(4, 185 + 100 * i, 12, 20,
                 i == (int)selected_mode ? ILI9488_BLACK : ILI9488_WHITE);
    }
    fillRect(0, 440, SCREEN_WIDTH, SCREEN_HEIGHT - 440, ILI9488_WHITE);
    if ((selected_mode == MANUAL_MODE) || (selected_mode == AUTONOMOUS_MODE)){
        ILI9488_printText("B2: Start game", 76, 449, ILI9488_BLACK, ILI9488_WHITE, 2);
    }
    else{
        ILI9488_printText("Not available yet", 58, 449, ILI9488_BLACK, ILI9488_WHITE, 2);
    }
}

void display_timer(void){
    char timer_text[6];

    timer_text[0] = '0';
    timer_text[1] = '0' + remaining_seconds / 60;
    timer_text[2] = ':';
    timer_text[3] = '0' + (remaining_seconds % 60) / 10;
    timer_text[4] = '0' + remaining_seconds % 10;
    timer_text[5] = '\0';

    ILI9488_printText(timer_text, 100, 48, ILI9488_WHITE, ILI9488_BLACK, 4);
}

void update_timer(void){
    uint32_t elapsed = system_ms - game_start;
    uint32_t seconds;

    if (elapsed >= GAME_DURATION_MS){
        seconds = 0;
    }
    else{
        seconds = (GAME_DURATION_MS - elapsed + 999U) / 1000U;
    }

    if (seconds != remaining_seconds){

        //Update Minutes
        if (seconds / 60 != remaining_seconds / 60){
            drawChar(124, 48, '0' + seconds / 60,
                     ILI9488_WHITE, ILI9488_BLACK, 4);
        }

        //Update Tens of Seconds
        if ((seconds % 60) / 10 != (remaining_seconds % 60) / 10){
            drawChar(172, 48, '0' + (seconds % 60) / 10,
                     ILI9488_WHITE, ILI9488_BLACK, 4);
        }

        //Update Ones of Seconds
        if (seconds % 10 != remaining_seconds % 10){
            drawChar(196, 48, '0' + seconds % 10,
                     ILI9488_WHITE, ILI9488_BLACK, 4);
        }

        remaining_seconds = seconds;
    }
}

void manual_control(void){
    uint32_t current_systick = system_ms;

    if (current_systick - last_imu >= IMU_INTERVAL){
        if (read_roll_pitch(&roll, &pitch)){

            filtered_roll = (FILTER_PREVIOUS * filtered_roll) + (FILTER_CURRENT * roll);
            filtered_pitch = (FILTER_PREVIOUS * filtered_pitch) + (FILTER_CURRENT * pitch);

            static uint32_t last_print = 0;

           // if(current_systick - last_print >= 100U){
               // printf("Roll: %.2f | Pitch: %.2f | Filtered Roll: %.2f | Filtered Pitch: %.2f\n",
                  //  roll, pitch, filtered_roll, filtered_pitch);

               // last_print = current_systick;
         //   }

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

//AUTONOMOUS MAZE-SOLVING
void auton_control(void){

    uint32_t current_systick = system_ms;
    float auton_stepper_x;
    float auton_stepper_y;

    // Update motor targets every 20 ms
    if(current_systick - last_auton >= AUTON_INTERVAL){
        last_auton = current_systick;
        if(ball_detected &&
           stepper_angles(pixyx, pixyy,
                          &auton_stepper_x,
                          &auton_stepper_y)){

            stepper_set_y(auton_stepper_y);
            stepper_set_x(auton_stepper_x);
        }
    }
    // Move motors every 5 ms
    if(current_systick - last_step >= STEPPER_INTERVAL){
        stepper_move_y();
        stepper_move_x();
        last_step = current_systick;
    }
}

void check_win_lose(void){
    //Lose Condition
    if (system_ms - game_start >= GAME_DURATION_MS){
        gameState = LOSE;
        return;
    }

    //Win Condition
    int row, col;
    if (ball_detected && pixy_grid_convert(pixyx,pixyy,&row, &col)){
        if ((row == GOAL_ROW) && col == GOAL_COL){
            gameState = WIN;
        }
    }
}

void display_end_screen(void){
    fillScreen(ILI9488_WHITE);

    if (gameState == WIN){
        ILI9488_printText("YOU WIN!", 40, 75, ILI9488_DARKGREEN, ILI9488_WHITE, 5);
    }
    else{
        ILI9488_printText("YOU LOSE...", 28, 75, ILI9488_RED, ILI9488_WHITE, 4);
    }

    fillRect(20, 190, 280, 70, ILI9488_DARKGREEN);
    ILI9488_printText("Try Again", 52, 209, ILI9488_WHITE, ILI9488_DARKGREEN, 4);
    ILI9488_printText("B1", 148, 270, ILI9488_BLACK, ILI9488_WHITE, 2);

    fillRect(20, 320, 280, 70, ILI9488_NAVY);
    ILI9488_printText("Main Menu", 52, 339, ILI9488_WHITE, ILI9488_NAVY, 4);
    ILI9488_printText("B2", 148, 400, ILI9488_BLACK, ILI9488_WHITE, 2);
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
    pixyx = 0;
    pixyy = 0;

    //Initialize Gameplay Screen
    drawMaze();
    display_timer();
    speaker_start();

    //Reset Timing Variables
    game_start = system_ms;
    last_imu = game_start;
    last_step = game_start;
    last_pixy = game_start;
    last_lcd = game_start;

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

    
    //Initialize LCD in portrait mode
    screen_init();

    //Initialize Buttons
    init_buttons();

    if (!IMU_Init()){
        printf("IMU initialization failed\n");
            while (1){
        }
    }

    //Initialize Stepper Motors
    stepper_init();
    XMC_Delay(100);

    //Display Title Screen
    drawTitle();
    ILI9488_printText("B2: Play", 112, 396, ILI9488_BLACK, ILI9488_WHITE, 2);

    while (1){
        
        bool b1 = button_pressed(1);
        bool b2 = button_pressed(2);

        switch (gameState){

            case MAIN_MENU:
                if (b2){
                    selected_mode = MANUAL_MODE;
                    modeSelection();
                    ILI9488_printText("B1: Select  B2: Confirm", 22, 138, ILI9488_BLACK, ILI9488_WHITE, 2);
                    display_mode_selection();
                    gameState = MODE_SELECTION;
                }
                break;

            case MODE_SELECTION:
                if (b1){
                    if (selected_mode == MANUAL_MODE){
                        selected_mode = AUTONOMOUS_MODE;
                    }
                    else if (selected_mode == AUTONOMOUS_MODE){
                        selected_mode = MAZE_SETUP_MODE;
                    }
                    else{
                        selected_mode = MANUAL_MODE;
                    }
                    display_mode_selection();
                }
                else if ((b2 && selected_mode == MANUAL_MODE) || (b2 && selected_mode == AUTONOMOUS_MODE)){
                    start_game();
                }
                break;

            case PLAYING:

                update_timer(); // Updates remaining_seconds only while LCD refresh is disabled.
                check_win_lose();

                if (gameState == PLAYING){
                    if (selected_mode == MANUAL_MODE){
                        manual_control();
                    }
                    if (selected_mode == AUTONOMOUS_MODE){
                        auton_control();

                    }
                    //Pixy2 Marble Tracking
                    if (system_ms - last_pixy >= PIXY_INTERVAL){
                        ball_detected = get_blocks(&pixyx, &pixyy); //gets actual ball location
                        last_pixy = system_ms;

                        //maps to LCD, erases old marble and draws new one
                        //if not detected, marble stays at last position
                        updateMarble(ball_detected, (int)pixyx, (int)pixyy);
                    }
                    
                    check_win_lose();
                }
                if (gameState == WIN || gameState == LOSE){
                    speaker_stop();
                    stepper_level();  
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
                    drawTitle();
                    ILI9488_printText("B2: Play", 112, 396, ILI9488_BLACK, ILI9488_WHITE, 2);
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