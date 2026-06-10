////////////////////////////////////////
//  UnixDecode.c                      //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

/*  
      Possibility's for received UART Signal: 

'1'   200ms signal received by the DCF77 Antenna 
'0'   100ms signal received by the DCF77 Antenna 
'X'   incorrect signal received by the DCF77 Antenna 
'M'   Minute marker received by the DCF77 Antenna 
'P'   Parity incorrect for the received signal
'+'   To much signals received (array overflow) more than 60 signals in one minute
'-'   To little signals received less than 58 signals in one minute
'U'   UNIX timestamp indicator, after the U the unix timestamp will follow 
'1780135222'  UNIX timestamp example 
'Z'   Indicates it is summer time, follows directly after the UNIX timestamp
'W'   Indicates it is winter time, follows directly after the UNIX timestamp
*/


#include "unixDecode.h"
#include "ctimer.h"
#include "serial.h"
#include "serial_lpuart2.h"
#include "menu.h"


#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>

UTC_Time utc;               //Create a stuct in which UTC time can be stored 
UTC_Time local;               //Create a stuct in which Local time can be stored 

uint32_t UnixReceived = 0;          // variable to store the received UNIX value
uint8_t SummerTimeReceived = 0;     // variable to store if summer or wintertime is received 1 = summer, 0 = winter
uint8_t unixTimeout = 0;            // variable to store the amount of minutes a invalid UNIX timestamp is recieved 
int data = 0;
bool uartSignalFlag = false;        // Is the microcontroller receiving a signal? 
bool uartSyncFlag = false;          // Is the microcontroller synchronised with a valid UNIX value? 
static bool unixReceiving = false;  // Is the microcontroller currently receiving a new Unix value? 

static const int daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31}; // Store the amount of days for each month (if there is no leap year)

//function to check if it is a leap year 
int isLeapYear(int year){           
    return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
}

//function to convert the 32bit unix time value to UTC time 
void UnixToUTC(uint32_t unixTime, UTC_Time *utc)        //32bit unsigned interger containing the Unix timestamp and pointer to a struct where the converted time is stored 
{
    uint32_t seconds = unixTime;        //copy to store the unix timestamp (seconds since 1 january 1970)

    utc->second = seconds % 60;         //modulo operator-> what is left over after a division by this number = currect amount of seconds
    seconds /= 60;                      //remove the seconds from the unix timestamp 

    utc->minute = seconds % 60;         //modulo operator-> what is left over after a division by this number = currect amount of minutes
    seconds /= 60;                      //remove the minutes from the unix timestamp 

    utc->hour = seconds % 24;           //modulo operator-> what is left over after a division by this number = currect amount of hours since 1 january 1970

    uint32_t days = seconds / 24;       //convert the hours since 1 january 1970 to days 

    int year = 1970;                    //value to store the start year of the unix timestamp (1970)

    //calculate the years since 1 january 1970 from the days, taking leap years into account 
    while (1)
    {
        int daysInYear = isLeapYear(year) ? 366 : 365;      // change the amount of days in a year if there is a leap year 

        if (days >= daysInYear)
        {
            days -= daysInYear;
            year++;
        }
        else
        {
            break;
        }
    }

    utc->year = year;   //store the value of the current year

    int month = 0;      //value to store the currect month in 

    //function to calculate the current month and day from days since 1 january 1970 
    while (1)
    {
        int dim = daysInMonth[month];               //new value to store the days in a month that can year depending on if there is a leap year

        if (month == 1 && isLeapYear(year))         //change days in the month for february is there is a leap year
        {
            dim = 29;
        }

        if (days >= dim)                            //if the number of days is greater than there are days in a month go to the next month
        {
            days -= dim;
            month++;
        }
        else
        {
            break;
        }
    }

    utc->month = month + 1;                  //store the value of the current month (+1 because the array start at 0)
    utc->day = days + 1;                     //store the value of the current day (+1 because the array start at 0)
}

//function to convert UNIX time to local lime depending on summer of winter time 
void UnixToLocalTime(uint32_t unixTime, UTC_Time *local){
    uint32_t localUnix;

    if(SummerTimeReceived){                 //if summer time is received then the local time is UTC + 2hours = UNIX + 7200 seconds
        localUnix = unixTime + 7200;
    }
    else{                                   //if winter time is received then the local time is UTC + 1hour = UNIX + 3600 seconds
        localUnix = unixTime + 3600;
    }

    UnixToUTC(localUnix, local);
}

//function to decode the received UART signal 
void handle_lpuart2_rx(void)
{
    while(serial_lpuart2_rxcnt() > 0)           //while a signal is being received 
    {
        uartSignalFlag = true;                  //set the receiving signal flag high 
        data = serial_lpuart2_getchar();    //store the received data in the integer variable 'data'

        if(data == 'U')                         //if the value of data is 'U' (the Unix timestamp will follow next)
        {
            UnixReceived = 0;                   //Reset the last known value for the unix timestamp 
            unixReceiving = true;               //Set the flag that a new Unix time is coming  
        }
        else if(data == '+' || data == '-' || data == 'P')  //if no valid UNIX timestamp is received 
        {
            unixTimeout++;                                 //increase the counter 
            if (unixTimeout >= 60)                         //if no valid UNIX timestamp is received the last horu 
            {
                uartSyncFlag = false;                      //Set the Synchronistation flag to false 
            }
        }   
        else if(unixReceiving && data >= '0' && data <= '9')    //if a Unix timestamp is received and the values are all between 0 and 9
        {
            UnixReceived = (UnixReceived * 10) + (data - '0');  //create a uint32t from the seperatly received characters.
                                                                //*10 for each character so they will stand one after another 
                                                                // + data - '0' to convert ASCII to normal digits (ASCII 0 starts at 48, so you need to subtract that from all digits)
        }
        else if(unixReceiving && data == 'Z')           //if a UNIX timestamp is being received and a Z
        {
            SummerTimeReceived = 1;         //it is summer time 
            UNIX = UnixReceived;            //update unix timestamp
            unixReceiving = false;          //indicate that the receiving of the unix timestamp is finished and fully processed 
            uartSyncFlag = true;            //inidicate that a new unix timestamp has been synchronised 
            unixTimeout = 0;                    //reset timeout counter

            printf("\nSYNC UNIX: %lu SUMMER\r\n\n", UNIX); 
        }
        else if(unixReceiving && data == 'W')           //if a UNIX timestamp is being received and a W
        {
            SummerTimeReceived = 0;         //it is NOT summer time
            UNIX = UnixReceived;            //update unix timestamp
            unixReceiving = false;          //indicate that the receiving of the unix timestamp is finished and fully processed 
            uartSyncFlag = true;            //inidicate that a new unix timestamp has been synchronised 
            unixTimeout = 0;                    //reset timeout counter

            printf("\nSYNC UNIX: %lu WINTER\r\n\n", UNIX);
        }
        else
        {
            if(!unixReceiving && data != '\r' && data != '\n')  // if no unix timestamp is beging received of a \r or a \n 
            {
                printf("RX: %c\r\n", data);                     // print RX: and the received data 
                
            }  
        }
    }
}

