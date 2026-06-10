////////////////////////////////////////
//  leds.c                            //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include "leds.h"
#include <stdbool.h>
#include "unixDecode.h"

void leds_init(void)
{
    // Enable modules and leave others unchanged
    // GPIO3: [1] = Peripheral clock is enabled
    // PORT3: [1] = Peripheral clock is enabled
    MRCC0->MRCC_GLB_CC1_SET = MRCC_MRCC_GLB_CC1_PORT3(1);
    MRCC0->MRCC_GLB_CC1_SET = MRCC_MRCC_GLB_CC1_GPIO3(1);

    // Release modules from reset and leave others unchanged
    // GPIO3: [1] = Peripheral is released from reset
    // PORT3: [1] = Peripheral is released from reset
    MRCC0->MRCC_GLB_RST1_SET = MRCC_MRCC_GLB_RST1_PORT3(1);
    MRCC0->MRCC_GLB_RST1_SET = MRCC_MRCC_GLB_RST1_GPIO3(1);

    // From section 11.4 Initialization (NXP, 2024)
    //
    // 1. Initialize the pin functions:
    //    -  Initialize single pin functions by writing appropriate values to
    //       PCRn
    //    -  Initialize multiple pins (up to 16) with the same configuration by
    //       writing appropriate values to Global Pin Control Low (GPCLR) or
    //       Global Pin Control High (GPCHR).
    // 2. Lock the configuration for a given pin, by writing 1 to PCRn [LK], so
    //    that it cannot be changed until the next reset.

    // 1. & 2.
    //
    // Configure pins P3_13, P3_12 and P3_0
    // LK : [1] = Locks this PCR
    // INV: [0] = Does not invert
    // IBE: [0] = Disables
    // MUX: [0000] = Alternative 0 (GPIO)
    // DSE: [0] = low drive strength is configured on the corresponding pin,
    //            if the pin is configured as a digital output
    // ODE: [0] = Disables
    // SRE: [0] = Fast
    // PE:  [0] = Disables
    // PS:  [0] = n.a.
    PORT3->PCR[13] = PORT_PCR_LK(1);
    PORT3->PCR[12] = PORT_PCR_LK(1);
    PORT3->PCR[0] = PORT_PCR_LK(1);

    // From section 12.5 Initialization (NXP, 2024)
    //
    // 1. Initialize the GPIO pins for the output function:
    //    a. Configure the output logic value for each pin by using Port Data
    //       Output (PDOR).
    //    b. Configure the direction for each pin by using Port Data Direction
    //       (PDDR).
    // 2. Interrupt function not used.

    // 1. a.
    //
    // PDO13, PDO12 and PDO0: [1] = Logic level 1 – LEDs off
    GPIO3->PDOR |= (1<<13) | (1<<12) | (1<<0);

    // 1. b.
    //
    // PDD13, PDO12 and PDO0: [1] = Output
    GPIO3->PDDR |= (1<<13) | (1<<12) | (1<<0);
}

void led_red_on(void)
{
    GPIO3->PCOR = (1<<12);
}

void led_red_off(void)
{
    GPIO3->PSOR = (1<<12);
}

void led_red_toggle(void)
{
    GPIO3->PTOR = (1<<12);
}

void led_green_on(void)
{
    GPIO3->PCOR = (1<<13);
}

void led_green_off(void)
{
    GPIO3->PSOR = (1<<13);
}

void led_green_toggle(void)
{
    GPIO3->PTOR = (1<<13);
}

void led_blue_on(void)
{
    GPIO3->PCOR = (1<<0);
}

void led_blue_off(void)
{
    GPIO3->PSOR = (1<<0);
}

void led_blue_toggle(void)
{
    GPIO3->PTOR = (1<<0);
}

void led_yellow_on(void)
{
    GPIO3->PCOR = (1<<12) | (1<<13);
}

void led_yellow_off(void)
{
    GPIO3->PSOR = (1<<12) | (1<<13);
}

void led_yellow_toggle(void)
{
    GPIO3->PTOR = (1<<12) | (1<<13);
}

void sync_led(bool *uartSignalFlag, bool *uartSyncFlag)
{
        if(*uartSyncFlag){
            *uartSignalFlag = false;
            led_green_toggle();
            led_red_off();
            led_blue_off();
        }
        else if(*uartSignalFlag){
            *uartSignalFlag = false;
            led_blue_toggle();
            led_green_off();
            led_red_off();
        }
        else{
            *uartSignalFlag = false;
            led_red_toggle();
            led_green_off();
            led_blue_off();
        }
}