////////////////////////////////////////
//  clock_update.h                    //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef CLOCK_UPDATE_H
#define CLOCK_UPDATE_H

#include <MCXA153.h>
#include <stdbool.h>

void clock_init(void);
void update_clock(void);

#endif // CLOCK_UPDATE_H