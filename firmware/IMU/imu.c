#include "cybsp.h"
#include "cy_utils.h"
#include "xmc_i2c.h"
#include "xmc_gpio.h"
#include <stdint.h>
#include <stdbool.h>

#define BNO055_ADDR (0x28 << 1)
#define RECEIVE_FLAG (XMC_I2C_CH_STATUS_FLAG_RECEIVE_INDICATION | XMC_I2C_CH_STATUS_FLAG_ALTERNATIVE_RECEIVE_INDICATION)
#define I2C_CH XMC_I2C0_CH1

bool i2c_tx_ready(void)
{
    uint32_t timeout = 100000;

    while (XMC_USIC_CH_GetTransmitBufferStatus(I2C_CH) ==
           XMC_USIC_CH_TBUF_STATUS_BUSY)
    {
        if (--timeout == 0){
            XMC_USIC_CH_SetTransmitBufferStatus(
                I2C_CH,
                XMC_USIC_CH_TBUF_STATUS_SET_IDLE
            );

            XMC_I2C_CH_ClearStatusFlag(I2C_CH, 0xFFFFFFFFU);

            return false;
        }
    }

    return true;
}

bool check_ack(){   
    //wait until ack is recieved
    for(int i = 0; i < 100000; i++){
        if((XMC_I2C_CH_GetStatusFlag(I2C_CH) & XMC_I2C_CH_STATUS_FLAG_ACK_RECEIVED) == 0U){
            continue;
        }
        else{
            XMC_I2C_CH_ClearStatusFlag(I2C_CH, XMC_I2C_CH_STATUS_FLAG_ACK_RECEIVED); //clear ACK flag
            return true;
        }
    }
    XMC_I2C_CH_ClearStatusFlag(I2C_CH, XMC_I2C_CH_STATUS_FLAG_ACK_RECEIVED); //clear ACK flag
    return false;
}

bool check_receive(){
    // Wait until data is received
    for(int i = 0; i < 100000; i++){
        if((XMC_I2C_CH_GetStatusFlag(I2C_CH) & RECEIVE_FLAG) == 0U){
            continue;
        }
        else{
            XMC_I2C_CH_ClearStatusFlag(I2C_CH, RECEIVE_FLAG);
            return true;
        }
    }
    XMC_I2C_CH_ClearStatusFlag(I2C_CH, RECEIVE_FLAG);
    return false;
}


bool write_reg(uint8_t reg, uint8_t val){
    bool success = false;

    XMC_I2C_CH_ClearStatusFlag(I2C_CH, 0xFFFFFFFFU);

    //send the chip address to start transaction
    XMC_I2C_CH_MasterStart(I2C_CH, BNO055_ADDR, XMC_I2C_CH_CMD_WRITE);
    if (!check_ack()){
        XMC_USIC_CH_SetTransmitBufferStatus(
            I2C_CH,
            XMC_USIC_CH_TBUF_STATUS_SET_IDLE
        );

        XMC_I2C_CH_MasterStop(I2C_CH);
        return false;
    }

    //trasmit the reg address
    XMC_I2C_CH_MasterTransmit(I2C_CH, reg);
    if (!check_ack()){
        XMC_USIC_CH_SetTransmitBufferStatus(
            I2C_CH,
            XMC_USIC_CH_TBUF_STATUS_SET_IDLE
        );

        XMC_I2C_CH_MasterStop(I2C_CH);
        return false;
    }


    //transit the val address
    XMC_I2C_CH_MasterTransmit(I2C_CH, val);
    if (!check_ack()){
        XMC_USIC_CH_SetTransmitBufferStatus(
            I2C_CH,
            XMC_USIC_CH_TBUF_STATUS_SET_IDLE
        );

        XMC_I2C_CH_MasterStop(I2C_CH);
        return false;
    }

    XMC_I2C_CH_MasterStop(I2C_CH);

    success = true;
    return success;
}

bool read_reg(uint8_t reg, uint8_t* data, uint8_t amount){
    bool success = false;

    XMC_I2C_CH_ClearStatusFlag(I2C_CH, 0xFFFFFFFFU);

    if (!i2c_tx_ready()) {
        return false;
    }


    //send the chip address to start transaction
    XMC_I2C_CH_MasterStart(I2C_CH, BNO055_ADDR, XMC_I2C_CH_CMD_WRITE);
    if (!check_ack()){
        XMC_USIC_CH_SetTransmitBufferStatus(
            I2C_CH,
            XMC_USIC_CH_TBUF_STATUS_SET_IDLE
        );

        XMC_I2C_CH_MasterStop(I2C_CH);
        return false;
    }

    //trasmit the reg address
    XMC_I2C_CH_MasterTransmit(I2C_CH, reg);
    if (!check_ack()){
        XMC_USIC_CH_SetTransmitBufferStatus(
            I2C_CH,
            XMC_USIC_CH_TBUF_STATUS_SET_IDLE
        );

        XMC_I2C_CH_MasterStop(I2C_CH);
        return false;
    }

    //switch from write to read without losing the bus
    XMC_I2C_CH_MasterRepeatedStart(I2C_CH, BNO055_ADDR,XMC_I2C_CH_CMD_READ);
    if (!check_ack()){
        XMC_USIC_CH_SetTransmitBufferStatus(
            I2C_CH,
            XMC_USIC_CH_TBUF_STATUS_SET_IDLE
        );
        
        XMC_I2C_CH_MasterStop(I2C_CH);
        return false;
    }

    //gettings data
    for(int i = 0; i < amount; i++){
        if(i == amount - 1){
            XMC_I2C_CH_MasterReceiveNack(I2C_CH);
        }
        else{
            XMC_I2C_CH_MasterReceiveAck(I2C_CH);
        }
        if (!check_receive()){
            if (i2c_tx_ready()){
                XMC_I2C_CH_MasterStop(I2C_CH);
            }
            return false;
        }
        data[i] = XMC_I2C_CH_GetReceivedData(I2C_CH);

    }

    XMC_I2C_CH_MasterStop(I2C_CH);

    success = true;
    return success;

}

bool IMU_Init(void){
    //from power on to config time
    //XMC_Delay(1000);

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
    uint8_t data[4];

    if (!read_reg(0x1C, data, 4)) {
        return false;
    }

    int16_t raw_roll = (int16_t)((data[1] << 8) | data[0]);
    int16_t raw_pitch = (int16_t)((data[3] << 8) | data[2]);

    *roll = raw_roll / 16.0f;
    *pitch = raw_pitch / 16.0f;

    return true;
}
/* [] END OF FILE */
