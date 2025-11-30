// i2c_drive.h
#ifndef __I2C_DRIVE_H__
#define __I2C_DRIVE_H__

#include "stm32f10x.h"
#include "gpio.h" 


void i2c_init(uint8_t i2c, uint16_t ccr_value);
void i2c_start(uint8_t i2c);
void i2c_add(uint8_t i2c, uint8_t address_7bit, uint8_t RW);
void i2c_data(uint8_t i2c, uint8_t data);
void i2c_stop(uint8_t i2c);
void i2c_write_bytes(uint8_t i2c, uint8_t address_7bit, uint8_t *data, uint16_t len);

#endif
