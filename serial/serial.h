////////////////////////////////////////
//  serial.h                          //
//  Created on: 2024-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef SERIAL_H
#define SERIAL_H

#include <MCXA153.h>

void serial_init(const uint32_t baudrate);
void serial_putchar(int data);
int serial_getchar(void);
uint32_t serial_rxcnt(void);

#endif // SERIAL_H
