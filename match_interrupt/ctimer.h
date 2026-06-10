////////////////////////////////////////
//  ctimer.h                          //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef CTIMER_H
#define CTIMER_H

#include <MCXA153.h>
#include <stdbool.h>

// -----------------------------------------------------------------------------
// Shared type definitions
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Shared variables
// -----------------------------------------------------------------------------
extern volatile bool ctimer_timeout_flag;
extern uint32_t UNIX; 

// -----------------------------------------------------------------------------
// Shared function prototypes
// -----------------------------------------------------------------------------
void ctimer_match_interrupt_init(void);

#endif // CTIMER_H