#include "xmc_gpio.h"
#include "xmc_common.h"
#include "cybsp.h"
#include "speaker.h"
#include "xmc_dac.h"

#define DAC_CHANNEL 0
#define TIMER_RATE 8000 //8 interrupts per ms
#define DAC_HIGH 2304 // 2048 + 256
#define DAC_LOW 1792 //2048 - 256
#define MELODY_SIZE 142

static int32_t phase = 0;
static volatile bool playing = false;
static uint32_t note_index = 0;
static uint32_t duration_count = 0;


typedef struct {
    int freq;
    int duration_ms;
} Note;

//made array song, used chatgpt to help make it instead of manual input of all the numbers
static const Note melody[] = {


    {262,600}, {330,300}, {392,300},
    {330,600}, {294,600},

    {262,600}, {330,300}, {440,300},
    {392,600}, {330,600},

    {349,600}, {440,300}, {523,300},
    {440,600}, {392,600},

    {330,600}, {392,300}, {494,300},
    {392,600}, {294,600},

    {392,400},

    {262,200}, {330,200}, {392,200}, {523,200},
    {392,200}, {330,200}, {294,200}, {392,200},

    {330,200}, {392,200}, {440,200}, {523,200},
    {587,200}, {523,200}, {440,200}, {392,200},

    {349,200}, {440,200}, {523,200}, {698,200},
    {523,200}, {440,200}, {392,200}, {349,200},

    {392,200}, {494,200}, {587,200}, {784,200},
    {587,200}, {494,200}, {440,200}, {392,200},

    {440,200}, {523,200}, {659,200}, {523,200},
    {587,200}, {659,200}, {784,200}, {659,200},

    {523,200}, {659,200}, {784,200}, {880,200},
    {784,200}, {659,200}, {587,200}, {523,200},

    {494,200}, {587,200},

    {440,125}, {523,125}, {659,125}, {880,125},
    {659,125}, {523,125}, {440,125}, {523,125},

    {494,125}, {587,125}, {784,125}, {988,125},
    {784,125}, {587,125}, {494,125}, {587,125},

    {523,125}, {659,125}, {784,125}, {1047,125},
    {784,125}, {659,125}, {523,125}, {659,125},

    {587,125}, {698,125}, {880,125}, {1175,125},
    {880,125}, {698,125}, {587,125}, {698,125},

    {659,125}, {784,125}, {988,125}, {1319,125},
    {988,125}, {784,125}, {659,125}, {784,125},

    {880,125}, {784,125}, {880,125}, {988,125},
    {880,125}, {988,125}, {1047,125}, {988,125},

    {1047,125}, {880,125}, {1047,125}, {880,125},
    {1047,125}, {988,125}, {1047,125}, {988,125},

    {1175,125}, {988,125}, {1175,125}, {988,125},
    {1175,125}, {1047,125}, {1175,125}, {1047,125},

    {1319,250}, {988,250},
    {1319,250}, {988,250},
    {1568,250}, {1175,250},
    {1568,250}, {2093,250}
};

void speaker_start(){
    phase = 0;
    note_index = 0;
    duration_count = 0;
    playing = true;
}

void speaker_stop(void){

    playing = false;

    XMC_DAC_CH_Write(XMC_DAC0, DAC_CHANNEL, 2048);
}

void speaker_isr(){

    if(!playing) return;

    int freq = melody[note_index].freq;
    int duration = melody[note_index].duration_ms;

    phase += freq;

    if(phase >= TIMER_RATE){
        phase-=TIMER_RATE;
    }
    
    if(phase < TIMER_RATE / 2){
        XMC_DAC_CH_Write(XMC_DAC0, DAC_CHANNEL, DAC_HIGH);
    }
    else{
        XMC_DAC_CH_Write(XMC_DAC0, DAC_CHANNEL, DAC_LOW);
    }

    duration_count++;

    if(duration_count > duration * 8){ // times 8 because 8 interrupts per ms
        if(note_index < MELODY_SIZE){
            duration_count = 0;
            note_index++;
            phase = 0;
        }
        else{
            playing = false;
            XMC_DAC_CH_Write(XMC_DAC0, DAC_CHANNEL, 2048);
        }
    }
}