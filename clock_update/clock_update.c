////////////////////////////////////////
//  clock_update.c                    //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>

#include "clock_update.h"
#include "unixDecode.h"
#include "lpi2c.h"

//all dac-addresses are 0x60, it depends on which channel is selected
#define DAC_ADDRESS 0x60
#define DAC_INIT_ADDRESS 0x07       //initmask for 3 dac's simultaneously
#define MUX_ADDRESS 0x70            //address of the multiplexer because pin A0 to A2 are connected to GND

//because of these stepvalues, every end-value is the same.
#define DAC_STEP_SEC 69
#define DAC_STEP_MIN 69
#define DAC_STEP_HOUR 177
#define DAC_MAX 4071

// local functions declaration
void pca9548a_select(uint8_t channel);
void pca9548a_deselect(void);
void mcp4725_write(uint16_t value);
void write_dac(uint8_t channel, uint16_t value);

void clock_init(void){
    lpi2c_write(MUX_ADDRESS, DAC_INIT_ADDRESS, NULL, 0);    //init for all meters(H,M,S)
    for(uint16_t a = 0; a <= DAC_MAX; a+=23){
        mcp4725_write(a);
        for(uint32_t j = 0; j < 20000; j++){}
    }

    for(uint16_t d = DAC_MAX; ; d -=23){
        mcp4725_write(d);
        for(uint32_t j = 0; j < 20000; j++){}
        if(d == 0) break;   //otherwise negative value for dac => impossible
    }
    pca9548a_deselect();
}

void pca9548a_select(uint8_t channel){ //(CH)0 = sec. (CH)1 = min. (CH)2 = hrs.
    lpi2c_write(MUX_ADDRESS, (1 << channel), NULL, 0);
}

void pca9548a_deselect(void){
    lpi2c_write(MUX_ADDRESS, 0x00, NULL, 0);    //deselect all MUX channels
}

void mcp4725_write(uint16_t value){
    if(value > DAC_MAX) value = DAC_MAX;        //safetycheck for overwriting

    lpi2c_write(DAC_ADDRESS, (value >> 8) & 0x0F, (uint8_t[]){value & 0xFF}, 1); //first sending MSB (reg), followed by LSB (data), len = 1 because data = sizeof 1byte
}

void write_dac(uint8_t channel, uint16_t value){    //function to write the time
    pca9548a_select(channel);
    mcp4725_write(value);
    pca9548a_deselect();
}

void update_clock(void){
    if (uartSyncFlag == true) {
        write_dac(0, (local.second * DAC_STEP_SEC));
        write_dac(1, (local.minute * DAC_STEP_MIN));
        write_dac(2, (local.hour * DAC_STEP_HOUR));
        
    }else {
        write_dac(0, (local.second * DAC_STEP_SEC));  // update seconds

        if(local.second == 0){
            write_dac(1, (local.minute * DAC_STEP_MIN));  // update minutes when seconds are 0

            if(local.minute == 0){
                write_dac(2, (local.hour * DAC_STEP_HOUR));   // update hours when minutes are 0
            }
        }
    }
}