////////////////////////////////////////
//  temp_p3t1755.c                    //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include "temp_p3t1755.h"
#include "lpi2c.h"
#include <stdio.h>
#include "search.h"
// -----------------------------------------------------------------------------
// Local type definitions
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local function prototypes
// -----------------------------------------------------------------------------
volatile float temperature = 0;
// -----------------------------------------------------------------------------
// Local variables
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local function implementation
// -----------------------------------------------------------------------------
void p3t1755_init(void)
{
    lpi2c_controller_init();

    #ifdef DEBUG

    // Check connectivity by reading the control register. The POR value is
    // 0x28 (NXP, 2023).
    //
    uint8_t reg = p3t1755_get_configuration_reg();

    for(int i = 0; i < 1000000; i++)
    {

    }

    if(reg != 0x28)
    {   
        printf("reg = %x\n",reg);
        // Error
        while(1)
        {}
    }

    #endif
}

uint8_t p3t1755_get_configuration_reg(void)
{
    uint8_t data = 0;

    // Device address: 0b1001000 (P3T1755)
    // Pointer byte: 0b00000001 (Configuration register)
    lpi2c_read(0b1001000, 0b00000001, &data, 1);

    // Wait until the reading is finished
    while(lpi2c_busy())
    {}

    return data;
}

void p3t1755_set_configuration_reg(uint8_t val)
{
    // Device address: 0b1001000 (P3T1755)
    // Pointer byte: 0b00000001 (Configuration register)
    // Send one byte: val
    lpi2c_write(0b1001000, 0b00000001, &val, 1);
}

void p3t1755_get_temperature(void)
{
    uint8_t data[2] = {0};

    // Get temperature data from the P3T1755
    // Device address: 0b1001000 (P3T1755)
    // Pointer byte: 0b00000000 (Temperature register)
    lpi2c_read_polling(0b1001000, 0b00000000, data, 2);

    // Calculate temperature
    uint16_t temp_data = (int16_t)(data[0] << 4) | (data[1] >> 4);

    //static float temperature = 0;

    // Positive temperature?
    if((temp_data & 0b0000100000000000) == 0)
    {
        temperature = temp_data * 0.0625f;
    }
    else
    {
        temp_data = (~temp_data) & 0x0FFF;
        temperature = -((temp_data + 1) * 0.0625f);
    }

    //return temperature;
}