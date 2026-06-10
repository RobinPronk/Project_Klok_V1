////////////////////////////////////////
//  encoder_KY040.h                   //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef ENCODER_KY040_H
#define ENCODER_KY040_H

#include <MCXA153.h>

extern volatile int8_t count;
extern volatile int8_t button_count;
extern volatile uint32_t ms_start;
extern volatile uint32_t ms;
extern volatile uint8_t encoder_IRQ_disabled;

void encoder_init(void);
void encoder_pressed(void);
void encoder_turned(void);

#endif // ENCODER_KY040_H
