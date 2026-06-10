////////////////////////////////////////
//  lpi2c.h                           //
//  Created on: 2024-06-01            //
//  Author:    Gerjan Dekker          //
//  Author:    Robin Pronk            //
//  Author:    Thijs Rombout          //
////////////////////////////////////////

#ifndef LPI2C_H
#define LPI2C_H

#include <MCXA153.h>
#include <stdbool.h>

void lpi2c_controller_init(void);
bool lpi2c_busy(void);
void lpi2c_write(const uint8_t dev_address, const uint8_t reg, uint8_t *p, const uint32_t len);
void lpi2c_read(const uint8_t dev_address, const uint8_t reg, uint8_t *p, const uint32_t len);
void lpi2c_write_polling(const uint8_t dev_address, const uint8_t reg, uint8_t *p, const uint32_t len);
void lpi2c_read_polling(const uint8_t dev_address, const uint8_t reg, uint8_t *p, const uint32_t len);

#endif // LPI2C_H
