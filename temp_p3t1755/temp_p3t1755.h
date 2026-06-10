////////////////////////////////////////
//  temp_p3t1755.h                    //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef P3T1755_H
#define P3T1755_H

#include <MCXA153.h>

void p3t1755_init(void);
void p3t1755_set_configuration_reg(uint8_t val);
uint8_t p3t1755_get_configuration_reg(void);
void p3t1755_get_temperature(void);

extern volatile float temperature;


uint16_t p3t1755_get_t_low(void);
uint16_t p3t1755_get_t_high(void);

#endif // P3T1755_H