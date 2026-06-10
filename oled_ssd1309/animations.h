////////////////////////////////////////
//  animations.h                      //
//  Created on: 2026-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef ANIMATIONS_H_
#define ANIMATIONS_H_

// This example supports fixed frame settings:
// - frames of 64x64 pixels
// - 28 frames
// - 42 ms delay between frames
#define ANIMATION_WIDTH       (64)
#define ANIMATION_HEIGHT      (64)
#define ANIMATION_FRAME_COUNT (28)
#define ANIMATION_DELAY_MS    (42)

extern const unsigned char animation_geolocation[][512];
extern const unsigned char animation_computer[][512];
extern const unsigned char animation_computer[][512];

#endif // ANIMATIONS_H_
