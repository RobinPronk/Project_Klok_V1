////////////////////////////////////////
//  leds.h                            //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef LEDS_H
#define LEDS_H

#include <MCXA153.h>
#include <stdbool.h>

void leds_init(void);

void led_red_on(void);
void led_red_off(void);
void led_red_toggle(void);

void led_green_on(void);
void led_green_off(void);
void led_green_toggle(void);

void led_blue_on(void);
void led_blue_off(void);
void led_blue_toggle(void);

void led_yellow_on(void);
void led_yellow_off(void);
void led_yellow_toggle(void);

void sync_led(bool *uartSignalFlag, bool *uartSyncFlag);

#endif // LEDS_H
