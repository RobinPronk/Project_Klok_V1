////////////////////////////////////////
//  menu.h                            //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef MENU_H
#define MENU_H

#include <MCXA153.h>

void menu_handler (void);
void enco_to_menu (void);
void menu_start_display(void);
void menu_temp_display(void);
void menu_names_display(void);
void menu_time_display(void);
void display_temperature(void);
void display_time(void);
void display_names(void);

extern volatile uint8_t inside_menu;

typedef enum {
    menu_start,
    menu_temp,
    menu_names,
    menu_time,
    menu_count
}menu_t;

typedef enum{
    state_menu,
    state_menu_start,
    state_menu_temp,
    state_menu_names,
    state_menu_time,
}state_menu_t;


#endif // MENU_H