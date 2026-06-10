////////////////////////////////////////
//  distance.c                        //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include "distance.h"
#include "lptimer.h"
#include "leds.h"
#include <stdio.h> 

volatile uint32_t distance = 0;
volatile uint8_t state_distance = 0;
/* this is a place were the initialization will happen for the distance sensor */
void distance_init(void)
{
    /*configuratie pin 1_8/pin 1_9*/
    // Enable modules and leave others unchanged
    // GPIO1: [1] = Peripheral clock is enabled
    // PORT1: [1] = Peripheral clock is enabled
    MRCC0->MRCC_GLB_CC1 |= MRCC_MRCC_GLB_CC1_GPIO1(1);
    MRCC0->MRCC_GLB_CC0 |= MRCC_MRCC_GLB_CC0_PORT1(1);

    
    // Release modules from reset and leave others unchanged
    // GPIO1: [1] = Peripheral is released from reset
    // PORT1: [1] = Peripheral is released from reset
    MRCC0->MRCC_GLB_RST1 |= MRCC_MRCC_GLB_RST1_GPIO1(1);
    MRCC0->MRCC_GLB_RST0 |= MRCC_MRCC_GLB_RST0_PORT1(1);

    // Configure P1_8 Trigger pin Sensor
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
    PORT1->PCR[8] = PORT_PCR_LK(1) | PORT_PCR_MUX(0);

    // Configure P1_9 Echo pin Sensor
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
    PORT1->PCR[9] = PORT_PCR_LK(1) | PORT_PCR_IBE(1) | PORT_PCR_MUX(0);

    GPIO1->PDDR |= (1 << 8);   // P1_8 output (Trigger)
    GPIO1->PDDR &= ~(1 << 9);  // P1_9 input  (Echo)

}

/* Get the distance measured by the sensor in centimeters */
uint32_t get_distance(void)
{
   LPTMR0->CNR = 0; // reset counter

    set_trigger(); // send trigger signal
    uint32_t timeout = 30000;

    while((echo_read() == 0) && timeout--){
    }// wait for echo to go high

    if(timeout == 0){// timeout occurred, no echo received
        return 0;
    }

    LPTMR0->CNR = 0;
    uint32_t start = LPTMR0->CNR;

    while((echo_read() != 0) && timeout--){
    }// wait for echo to go low

    if(timeout == 0){// timeout occurred, echo signal stayed high for too long
        return 0;
    } 

    LPTMR0->CNR = 0;
    uint32_t stop = LPTMR0->CNR;

    uint32_t count = stop - start; // calculate elapsed time

    uint32_t count_cm = distance_to_cm(count);
        
    return count_cm;
}

/* Set the trigger signal for the distance sensor */
void set_trigger (void){
    GPIO1->PCOR = (1 << 8); // Set P1_8 low

    GPIO1->PSOR = (1 << 8); // Set P1_8 high
    for(volatile uint32_t i=0; i<100000; i++) {
        __NOP(); 
    } // Short delay

    GPIO1->PCOR = (1 << 8); // Set P1_8 low

}

/* Read the echo signal from the distance sensor */
uint8_t echo_read(void)
{
    return (GPIO1->PDIR & (1 << 9)) != 0;
}

/* Convert the distance measured in timer counts to centimeters */
uint32_t distance_to_cm(uint32_t distance)
{
    // Speed of sound is approximately 34300 cm/s, which is 0.0343 cm/µs
    // The distance measured is for the round trip, so we divide by 2
    return (distance * 0.0343) / 2;
}


/* Handle the distance measurement and update LEDs accordingly */
void handle_distance(void){
    distance = get_distance(); // Get the current distance reading

    if (distance <= 10 && distance > 0){
            state_distance = 1;     
        }

        if (distance <= 20 && distance > 10){
            state_distance = 2;
        }
        
        if (distance <= 30 && distance > 20){
            state_distance = 3;
        }
}