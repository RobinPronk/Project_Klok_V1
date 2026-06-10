////////////////////////////////////////
//  main.c                            //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#include <stdio.h>
#include <MCXA153.h>
#include <core_cm33.h>
#include <stdbool.h>

//include all the header files for the different modules
#include "serial.h"
#include "leds.h"
#include "fifo.h"
#include "encoder_KY040.h"
#include "lpi2c.h"
#include "temp_p3t1755.h"
#include "oled_ssd1309.h"
#include "Menu.h"
#include "lptimer.h"
#include "distance.h"
#include "ctimer.h"
#include "unixDecode.h"
#include "serial_lpuart2.h"
#include "clock_update.h"

// -----------------------------------------------------------------------------
// Local type definitions
// -----------------------------------------------------------------------------
#ifdef DEBUG
#define TARGETSTR "Debug"
#else
#define TARGETSTR "Release"
#endif

// -----------------------------------------------------------------------------
// Local function prototypes
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Local variables
// -----------------------------------------------------------------------------
volatile uint32_t ms = 0;
// -----------------------------------------------------------------------------
// Main application
// -----------------------------------------------------------------------------
int main(void)
{
    /*intialise serial communication*/
    serial_init(115200);
    printf("serial OK\n");

    //initialize serial communication between ATmega328P and FRDM-MCXA153
    serial_lpuart2_init(9600); 

    //initialize clock with interrupt every 1 second 
    ctimer_match_interrupt_init();  

    /*initialize systick timer*/
    SysTick_Config(48000);
    printf("Systick OK\n");

    //delay for start up of the oled otherwise it will not display when power off and on again.
    while(ms < 500){}

    /*initialize Low Power I^2C communication*/
    lpi2c_controller_init();
    printf("LPI2C OK\n");

    /*initialize Low Power Timer*/
    lptimer_init();
    printf("LPTIMER0 OK");

    /*initialize extern systems*/
    clock_init();
    leds_init();
    encoder_init();
    p3t1755_init();
    oled_init();
    distance_init();

    printf("All extern systems are initialised\r\n");

    /*startup of the oled display*/
    oled_setorientation(1);
    oled_setfont(Monospaced_plain_10);
    oled_clearscreen();
    menu_start_display();
    oled_update();

    printf("clock is initialised and ready to startup\r\n");
    printf("%s build %s %s\r\n", TARGETSTR, __DATE__, __TIME__);

    while (1)
    {
        handle_lpuart2_rx();        //Handle the incomming UART data 
  
        if(ctimer_timeout_flag == true)             //if there is an interrupt from the Ctimer (every second)
        {
            ctimer_timeout_flag = false;            //Reset the flag 
            printf("UNIX:\t %lu \r\n", UNIX);       //Display the current UNIX timestamp serial to PC 

        //UTC_Time utc;               //Create a stuct in which UTC time can be stored 
        UnixToUTC(UNIX, &utc);      //Convert UNIX time to UTC time and put it in the struct that was just created 

        printf("UTC:\t %04d-%02d-%02d %02d:%02d:%02d \r\n",     //display the UTC time over serial to PC
            utc.year,
            utc.month,
            utc.day,
            utc.hour,
            utc.minute,
            utc.second);

       // UTC_Time local;               //Create a stuct in which Local time can be stored 
        UnixToLocalTime(UNIX, &local);      //Convert UNIX time to Local time and put it in the struct that was just created 

        printf("LOCAL:\t %04d-%02d-%02d %02d:%02d:%02d\r\n\n",     //display the Local time over serial to PC 
            local.year,
            local.month,
            local.day,
            local.hour,
            local.minute,
            local.second);

        sync_led(&uartSignalFlag, &uartSyncFlag);        //indicate via the RGB led if a signal is being received and the time is synchronised
        }

        update_clock();        //update the clock display on the oled

        menu_handler();
        
        if(encoder_IRQ_disabled && ((ms - ms_start) >= 5)){
            // enabling interrupt because debouncing
            NVIC_EnableIRQ(GPIO2_IRQn);
        }
    }
}

void SysTick_Handler(void)
{
    ms++;
}

