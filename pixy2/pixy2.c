#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_i2c.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>

#define SYNC1 0xAE //16 bit sync (little endian)
#define SYNC2 0xC1
#define PACKET 0x20 // packet type
#define LENGTH 0x02 //packet length
#define SIG 0x08    // signature requested
#define BLOCKS 0x01 // maximum blocks
#define Pixysel XMC_SPI_CH_SLAVE_SELECT_0 // chip select 0 is for the pixy
#define TIMEOUT 500000

volatile uint8_t get_ball[6] = {SYNC1, SYNC2, PACKET, LENGTH, SIG, BLOCKS};
volatile uint8_t pixy_data[20];
volatile uint8_t pixy_receive;
volatile uint16_t pixy_x = 0; // pixydata bits 8-9 (little endian, 9 sent first as 8)
volatile uint16_t pixy_y = 0; // pixydata bits 10-11 (same thing, 11 sent as 10)
volatile uint16_t pixy_xprev = 0;
volatile uint16_t pixy_yprev = 0;

bool wait_tx(){ //just to avoid being stuck in limbo. might add more to catch other flags or whatever
    for (int i = 0;i<TIMEOUT;i++){
        if ((XMC_SPI_CH_GetStatusFlag(XMC_SPI1_CH1) & XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION) != 0U){
            XMC_SPI_CH_ClearStatusFlag(XMC_SPI1_CH1, XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION);
            return true;
        }}
        XMC_SPI_CH_ClearStatusFlag(XMC_SPI1_CH1, XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION);
        return false;
    }

bool wait_rx(){ 
    for (int i = 0;i<TIMEOUT;i++){
        if (((XMC_SPI_CH_GetStatusFlag(XMC_SPI1_CH1) & (XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION | XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION)) != 0U)){
            XMC_SPI_CH_ClearStatusFlag(XMC_SPI1_CH1, XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION);
            XMC_SPI_CH_ClearStatusFlag(XMC_SPI1_CH1, XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION);
            return true;
        }}
        XMC_SPI_CH_ClearStatusFlag(XMC_SPI1_CH1, XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION);
        XMC_SPI_CH_ClearStatusFlag(XMC_SPI1_CH1, XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION);
        return false;
        
    }


bool blocks_request(){
    XMC_SPI_CH_EnableSlaveSelect(XMC_SPI1_CH1, XMC_SPI_CH_SLAVE_SELECT_0);
    for (int i = 0;i<6;i++){
        XMC_SPI_CH_Transmit(XMC_SPI1_CH1, get_ball[i], XMC_SPI_CH_MODE_STANDARD);
        if (wait_tx() == false){
            XMC_SPI_CH_DisableSlaveSelect(XMC_SPI1_CH1);
            return false;} //wait for transaction to finish and clear flags
            if (wait_rx() == false){
            XMC_SPI_CH_DisableSlaveSelect(XMC_SPI1_CH1);
            return false;}
        XMC_SPI_CH_GetReceivedData(XMC_SPI1_CH1); // get rid of recieved data
        
} 
return true; //return true if successful, otherwise return false and deselect
}

bool blocks_recieve(){
    while (pixy_receive != 0xAF){
    XMC_SPI_CH_Receive(XMC_SPI1_CH1, XMC_SPI_CH_MODE_STANDARD);
    if (wait_rx() == false){
            XMC_SPI_CH_DisableSlaveSelect(XMC_SPI1_CH1);
            return false;} //just use previous data if failure
    pixy_receive = XMC_SPI_CH_GetReceivedData(XMC_SPI1_CH1);}
    
    for (int i = 0;i<20;i++){
        XMC_SPI_CH_Receive(XMC_SPI1_CH1, XMC_SPI_CH_MODE_STANDARD);
        if (wait_rx() == false){
            XMC_SPI_CH_DisableSlaveSelect(XMC_SPI1_CH1);
            return false;}
            pixy_receive = XMC_SPI_CH_GetReceivedData(XMC_SPI1_CH1);
            pixy_data[i] = pixy_receive;
    }       
    /*if ((i == 0 && pixy_receive != 0xAF) || (i == 1 && pixy_receive != 0xC1)){
        XMC_SPI_CH_DisableSlaveSelect(XMC_SPI1_CH1);
        return false;
    }*/
    pixy_xprev = pixy_x; //update current and previous x and y values
    pixy_yprev = pixy_y;
    pixy_x = ((uint16_t)pixy_data[9]<<8) | pixy_data[8];
    pixy_y = ((uint16_t)pixy_data[11]<<8) | pixy_data[10];
    XMC_SPI_CH_DisableSlaveSelect(XMC_SPI1_CH1);
    return true;
}

bool get_blocks(uint16_t* pixyx, uint16_t* pixyy){
    if (blocks_request() == false){
        return false;
    }
    if (blocks_recieve() == false){
        return false;
    };
    *pixyx = pixy_x;
    *pixyy = pixy_y;
    return true;
}
