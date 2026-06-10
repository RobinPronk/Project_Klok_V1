////////////////////////////////////////
//  serial_lpuart2.h                  //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef SERIAL_LPUART2_H
#define SERIAL_LPUART2_H

#include <MCXA153.h>

void serial_lpuart2_init(const uint32_t baudrate);
void serial_lpuart2_putchar(int data);
int serial_lpuart2_getchar(void);
uint32_t serial_lpuart2_rxcnt(void);

#endif // SERIAL_LPUART2_H