#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_spi.h"
#include <stdint.h>
#include <stdbool.h>

#define SYNC1 0xAE //16 bit sync (little endian)
#define SYNC2 0xC1
#define PACKET 0x20 // packet type
#define LENGTH 0x02 //packet length
#define SIG 0x08    // signature requested
#define BLOCKS 0x01 // maximum blocks
#define RSYNC1 0xAF //response sync (little endian)
#define RSYNC2 0xC1
#define RPACKET 0x21 //response type for blocks
#define BLOCK_LENGTH 14 //payload bytes for 1 block
#define SYNC_TRIES 1000 //max bytes to search for response sync
#define Pixysel XMC_SPI_CH_SLAVE_SELECT_0 // chip select 0 is for the pixy
#define TIMEOUT 500000
#define CHANNEL XMC_SPI1_CH0

volatile uint8_t get_ball[6] = {SYNC1, SYNC2, PACKET, LENGTH, SIG, BLOCKS};
volatile uint8_t pixy_data[20];
volatile uint8_t pixy_receive;
volatile uint16_t pixy_x = 0; // pixydata bits 8-9 (little endian, 9 sent first as 8)
volatile uint16_t pixy_y = 0; // pixydata bits 10-11 (same thing, 11 sent as 10)
volatile uint16_t pixy_xprev = 0;
volatile uint16_t pixy_yprev = 0;

bool wait_tx(){ //just to avoid being stuck in limbo. might add more to catch other flags or whatever
    for (int i = 0;i<TIMEOUT;i++){
        if ((XMC_SPI_CH_GetStatusFlag(CHANNEL) & XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION) != 0U){
            XMC_SPI_CH_ClearStatusFlag(CHANNEL, XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION);
            return true;
        }}
        XMC_SPI_CH_ClearStatusFlag(CHANNEL, XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION);
        return false;
    }

bool wait_rx(){ 
    for (int i = 0;i<TIMEOUT;i++){
        if (((XMC_SPI_CH_GetStatusFlag(CHANNEL) & (XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION | XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION)) != 0U)){
            XMC_SPI_CH_ClearStatusFlag(CHANNEL, XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION);
            XMC_SPI_CH_ClearStatusFlag(CHANNEL, XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION);
            return true;
        }}
        XMC_SPI_CH_ClearStatusFlag(CHANNEL, XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION);
        XMC_SPI_CH_ClearStatusFlag(CHANNEL, XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION);
        return false;
        
    }


bool blocks_request(){
    //clear any leftover flags from the last transaction
    XMC_SPI_CH_ClearStatusFlag(CHANNEL, XMC_SPI_CH_STATUS_FLAG_TRANSMIT_SHIFT_INDICATION |
        XMC_SPI_CH_STATUS_FLAG_RECEIVE_INDICATION | XMC_SPI_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION);
    XMC_SPI_CH_EnableSlaveSelect(CHANNEL, XMC_SPI_CH_SLAVE_SELECT_0);
    for (int i = 0;i<6;i++){
        XMC_SPI_CH_Transmit(CHANNEL, get_ball[i], XMC_SPI_CH_MODE_STANDARD);
        if (wait_tx() == false){
            XMC_SPI_CH_DisableSlaveSelect(CHANNEL);
            return false;} //wait for transaction to finish and clear flags
            if (wait_rx() == false){
            XMC_SPI_CH_DisableSlaveSelect(CHANNEL);
            return false;}
        XMC_SPI_CH_GetReceivedData(CHANNEL); // get rid of recieved data
        
} 
return true; //return true if successful, otherwise return false and deselect
}

//clock in a single byte
static bool read_byte(uint8_t* byte){
    XMC_SPI_CH_Receive(CHANNEL, XMC_SPI_CH_MODE_STANDARD);
    if (wait_rx() == false){
        return false;}
    pixy_receive = XMC_SPI_CH_GetReceivedData(CHANNEL);
    *byte = pixy_receive;
    return true;
}

//reads and validates one response, true only if it holds a good block
static bool read_response(){
    uint8_t prev = 0;
    uint8_t byte = 0;
    bool synced = false;

    //search for the 2 byte sync, giving up after SYNC_TRIES
    for (int i = 0;i<SYNC_TRIES && !synced;i++){
        prev = byte;
        if (read_byte(&byte) == false){
            return false;}
        synced = (prev == RSYNC1 && byte == RSYNC2);
    }
    if (!synced){
        return false;}
    pixy_data[0] = RSYNC1;
    pixy_data[1] = RSYNC2;

    //type, length
    for (int i = 2;i<4;i++){
        if (read_byte(&byte) == false){
            return false;}
        pixy_data[i] = byte;
    }
    //no ball in view (length 0) or pixy busy/error (other type)
    if (pixy_data[2] != RPACKET || pixy_data[3] != BLOCK_LENGTH){
        return false;}

    //checksum (bytes 4-5) then the block (bytes 6-19)
    uint16_t sum = 0;
    for (int i = 4;i<20;i++){
        if (read_byte(&byte) == false){
            return false;}
        pixy_data[i] = byte;
        if (i >= 6){
            sum += byte;}
    }
    return sum == (uint16_t)(((uint16_t)pixy_data[5]<<8) | pixy_data[4]);
}

bool blocks_recieve(){
    bool good = read_response();
    XMC_SPI_CH_DisableSlaveSelect(CHANNEL); //always deselect
    if (!good){
        return false;} //just use previous data if failure

    pixy_xprev = pixy_x; //update current and previous x and y values
    pixy_yprev = pixy_y;
    pixy_x = ((uint16_t)pixy_data[9]<<8) | pixy_data[8];
    pixy_y = ((uint16_t)pixy_data[11]<<8) | pixy_data[10];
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