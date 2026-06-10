////////////////////////////////////////
//  UnixDecode.h                      //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef UNIXDECODE_H
#define UNIXDECODE_H

#include <MCXA153.h>
#include <stdbool.h>

typedef struct                  //struct to store the UNIX to UTC/Local time value 
{
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
} UTC_Time;

extern UTC_Time utc;               //Create a stuct in which UTC time can be stored 
extern UTC_Time local;               //Create a stuct in which Local time can be stored 

extern uint32_t UnixReceived;           //indicate if a valid Unix timestamp is received
extern uint8_t SummerTimeReceived;      //inicate if summertime is received, if not it is wintertime
extern int data;
extern bool uartSignalFlag;             //indicate if a signal is being received 
extern bool uartSyncFlag;               //indicate if a valid Unix timestamp is received

void UnixToUTC(uint32_t unixTime, UTC_Time *utc);       //function to convert UNIX time to UTC time 
void handle_lpuart2_rx(void);                           //function to handle the incoming UART signal 
void UnixToLocalTime(uint32_t unixTime, UTC_Time *local);   //function to convert UNIX time to Local UNIX time  

#endif // UNIXDECODE_H