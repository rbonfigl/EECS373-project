#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_i2c.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>

#define BNO055_ADDR (0x28 << 1)
#define RECEIVE_FLAG (XMC_I2C_CH_STATUS_FLAG_RECEIVE_INDICATION | XMC_I2C_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION)
#define I2C_CH XMC_I2C0_CH1

void check_ack(){
    while((XMC_I2C_CH_GetStatusFlag(I2C_CH) & XMC_I2C_CH_STATUS_FLAG_ACK_RECEIVED) == 0U)
    {
        //wait for ACK from slave
    }
    XMC_I2C_CH_ClearStatusFlag(I2C_CH, XMC_I2C_CH_STATUS_FLAG_ACK_RECEIVED); //clear ACK flag
}
void check_receive(){
    // Wait until data is received
    while ((XMC_I2C_CH_GetStatusFlag(I2C_CH) & RECEIVE_FLAG) == 0U)
    {
        // Wait for received byte
    }
    XMC_I2C_CH_ClearStatusFlag(I2C_CH, RECEIVE_FLAG);
}


bool write_reg(uint8_t reg, uint8_t val){
    bool success = false;

    XMC_I2C_CH_ClearStatusFlag(I2C_CH, 0xFFFFFFFFU);

    //send the chip address to start transaction
    XMC_I2C_CH_MasterStart(I2C_CH, BNO055_ADDR, XMC_I2C_CH_CMD_WRITE);
    check_ack();

    //trasmit the reg address
    XMC_I2C_CH_MasterTransmit(I2C_CH, reg);
    check_ack();


    //transit the val address
    XMC_I2C_CH_MasterTransmit(I2C_CH, val);
    check_ack();

    XMC_I2C_CH_MasterStop(I2C_CH);

    success = true;
    return success;
}

bool read_reg(uint8_t reg, uint8_t* data, uint8_t amount){
    bool success = false;

    XMC_I2C_CH_ClearStatusFlag(I2C_CH, 0xFFFFFFFFU);

    //send the chip address to start transaction
    XMC_I2C_CH_MasterStart(I2C_CH, BNO055_ADDR, XMC_I2C_CH_CMD_WRITE);
    check_ack();

    //trasmit the reg address
    XMC_I2C_CH_MasterTransmit(I2C_CH, reg);
    check_ack();

    //switch from write to read without losing the bus
    XMC_I2C_CH_MasterRepeatedStart(I2C_CH, BNO055_ADDR,XMC_I2C_CH_CMD_READ);
    check_ack();

    //gettings data
    for(int i = 0; i < amount; i++){
        if(i == amount - 1){
            XMC_I2C_CH_MasterReceiveNack(I2C_CH);
        }
        else{
            XMC_I2C_CH_MasterReceiveAck(I2C_CH);
        }
        check_receive();
        data[i] = XMC_I2C_CH_GetReceivedData(I2C_CH);

    }

    XMC_I2C_CH_MasterStop(I2C_CH);

    success = true;
    return success;

}

bool IMU_Init(void){
    //from power on to config time
    XMC_Delay(700);

    //enter config mode
    if(write_reg(0x3D, 0x00) == false){
        return false;
    }

    XMC_Delay(30);

    //config IMU fusion mode
    if(write_reg(0x3D, 0x08) == false){
        return false;
    }

    XMC_Delay(30);

    return true;
}

//could maybe optimize
bool read_roll_pitch(float* roll, float* pitch){

    uint8_t rollYLSB = 0;
    uint8_t rollYMSB = 0;
    if(read_reg(0x1C, &rollYLSB,1) == false){
        return false;
    }
    if(read_reg(0x1D, &rollYMSB,1) == false){
        return false;
    }

    int16_t raw_roll = (int16_t)((rollYMSB << 8) | rollYLSB);
    *roll = raw_roll / 16.0f; //16 LSB


    uint8_t pitchXLSB = 0;
    uint8_t pitchXMSB = 0;
    if(read_reg(0x1E, &pitchXLSB,1) == false){
        return false;
    }
    if(read_reg(0x1F, &pitchXMSB,1) == false){
        return false;
    }
    int16_t raw_pitch = (int16_t)((pitchXMSB << 8) | pitchXLSB);
    *pitch = raw_pitch / 16.0f; //16 LSB

    
    return true;
}

/* [] END OF FILE */
