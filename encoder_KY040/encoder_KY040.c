////////////////////////////////////////
//  encoder_KY040.c                   //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include "encoder_KY040.h"
#include "leds.h"
#include "serial.h"
#include <stdio.h>
#include <core_cm33.h>
#include "Menu.h"




// -----------------------------------------------------------------------------
// Local type definitions
// -----------------------------------------------------------------------------
volatile int8_t count = 0;
volatile uint32_t last_interrupt_time = 0;
volatile uint8_t last_clk_state = 0;
volatile uint8_t last_dt_state = 0;
static uint8_t encoder_count = 0;
volatile int8_t button_count = 0;
volatile uint32_t ms_start = 0;
volatile uint8_t encoder_IRQ_disabled = 0;

// -----------------------------------------------------------------------------
// Local function prototypes
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local variables
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local function implementation
// -----------------------------------------------------------------------------

void encoder_init(void)
{
    // From section 14.3 Functional description (NXP, 2024)
    //
    // Before a module can be used, its clocks must be enabled (CC != 00) and it
    // must be released from reset (MRCC_GLB_RST [peripherals name] = 1). If a
    // module is not released from reset (MRCC_GLB_RST [peripherals name] = 0),
    // an attempt to access a register within that module is terminated with a
    // bus error.

    // Enable modules and leave others unchanged
    // GPIO2: [1] = Peripheral clock is enabled
    // PORT2: [1] = Peripheral clock is enabled
    MRCC0->MRCC_GLB_CC1 |= MRCC_MRCC_GLB_CC1_GPIO2(1);
    MRCC0->MRCC_GLB_CC0 |= MRCC_MRCC_GLB_CC0_PORT2(1);

    // Alternative
    // MRCC0->MRCC_GLB_CC1 |= (1<<0);
    // MRCC0->MRCC_GLB_CC1 |= (1<<8);

    // Release modules from reset and leave others unchanged
    // GPIO2: [1] = Peripheral is released from reset
    // PORT2: [1] = Peripheral is released from reset
    MRCC0->MRCC_GLB_RST1 |= MRCC_MRCC_GLB_RST1_GPIO2(1);
    MRCC0->MRCC_GLB_RST0 |= MRCC_MRCC_GLB_RST0_PORT2(1);

    // 1. & 2.
    //
    // Configure P2_1 Clock pin for the button
    // Configure P2_2 data pin for the button
    // Configure P2_3 switch pin for the button
    // LK : [1] = Locks this PCR
    // INV: [0] = Does not invert
    // IBE: [1] = Digital Input Buffer Enable, otherwise pin is used for analog
    // MUX: [0000] = Alternative 0 (GPIO)
    // DSE: [0] = low drive strength is configured on the corresponding pin,
    //            if the pin is configured as a digital output
    // ODE: [0] = Disables
    // SRE: [0] = Fast
    // PE:  [0] = Disables
    // PS:  [0] = n.a.
    PORT2->PCR[1] = PORT_PCR_LK(1) | PORT_PCR_IBE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(1) | PORT_PCR_MUX(0);
    PORT2->PCR[2] = PORT_PCR_LK(1) | PORT_PCR_IBE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(1) | PORT_PCR_MUX(0);
    PORT2->PCR[3] = PORT_PCR_LK(1) | PORT_PCR_IBE(1) | PORT_PCR_PE(1) | PORT_PCR_PS(1) | PORT_PCR_MUX(0);

    // ISF: [1] = Clear the flag
    // IRQC : [1001] = ISF and interrupt on falling edge
    // IRQC : [1010] = ISF and interrupt on falling edge
    GPIO2->ICR[1] = GPIO_ICR_ISF(1) | GPIO_ICR_IRQC(0b1001);
    GPIO2->ICR[3] = GPIO_ICR_ISF(1) | GPIO_ICR_IRQC(0b1010);

    GPIO2->PDDR &= ~(1 << 1);  // p2_1 input  (clock)
    GPIO2->PDDR &= ~(1 << 2);  // P2_2 input  (data)
    GPIO2->PDDR &= ~(1 << 3);  // P2_3 input (switch)

    last_clk_state = (GPIO2->PDIR & (1 << 1)) >> 1; // Read current clock state
    last_dt_state = (GPIO2->PDIR & (1 << 2)) >> 2; // Read current data state

    //NVIC set for GPIO 2
    NVIC_SetPriority(GPIO2_IRQn, 3);
    NVIC_ClearPendingIRQ(GPIO2_IRQn);
    NVIC_EnableIRQ(GPIO2_IRQn);

    // Globally enable interrupts
    __enable_irq();
}



void encoder_pressed(void)
{
    if(inside_menu == 0){
        if ((GPIO2->PDIR & (1 << 3)) == 0) { // Check if switch is pressed (active low)
            // Button is pressed
        
            button_count = 1;
        }
    }else{
        if ((GPIO2->PDIR & (1 << 3)) == 0) { // Check if switch is pressed (active low)
            // Button is pressed
        
            button_count = 0;
        }
    } 
}


void encoder_turned(void)
{
    // Lees de richting uit (Pin 2)
    uint8_t dt_state = (GPIO2->PDIR & (1 << 2)) >> 2;
    uint8_t clk_state = (GPIO2->PDIR & (1 << 1)) >> 1;

    if (clk_state != last_clk_state){
        encoder_count++;
        if (encoder_count == 1){//Be sure that there is  only one clk state change in one turn of the button
            if (clk_state != dt_state){// Check if the clk and dt states are different
                count++;
            }
            if(clk_state == dt_state){// Check if the clk and dt states are the same
                count--;
            }
        }else{// If there are more than one clk state changes in one turn of the button, reset the encoder count and do not change the count value
            encoder_count = 0;
        } 
    }
    /* menu range 
    if (count == 5){
        count = 0;
    }
    if (count == 255){
        count = 4;
    }*/
    last_clk_state = clk_state; 
    
    //for(uint32_t i = 0; i < 100000; i++); // Simple delay loop to debounce the button
}

void GPIO2_IRQHandler (void){
     // Clear the interrupt
    NVIC_ClearPendingIRQ(GPIO2_IRQn);

    // Interrupt handler triggered by P2_1?
    if((GPIO2->ISFR[0] & GPIO_ISFR_ISF1(1)) != 0)
    {
        // Clear the flag
        GPIO2->ISFR[0] = GPIO_ISFR_ISF1(1);

        NVIC_DisableIRQ(GPIO2_IRQn);

        ms_start = ms;
        encoder_IRQ_disabled = 1;

        encoder_turned();
    }
    // Interrupt handler triggered by P2_3
    if((GPIO2->ISFR[0] & GPIO_ISFR_ISF3(1)) != 0){

        GPIO2->ISFR[0] = GPIO_ISFR_ISF3(1);

        encoder_pressed();
    }
}