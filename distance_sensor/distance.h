////////////////////////////////////////
//  distance.h                        //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef DISTANCE_H
#define DISTANCE_H

#include <MCXA153.h>
#include <stdio.h>

extern volatile uint32_t distance;
extern volatile uint8_t state_distance;

void distance_init(void);
uint32_t get_distance(void);
void set_trigger(void);
uint8_t echo_read(void);
uint32_t distance_to_cm(uint32_t distance);
void handle_distance(void);

#endif // DISTANCE_H
