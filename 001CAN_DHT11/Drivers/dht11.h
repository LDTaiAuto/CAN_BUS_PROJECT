#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"
#include "gpio.h"
#include "delay.h"
#include <stdint.h>

#define DHT11_PORT     GPIOA
#define DHT11_PIN      0

#define DHT11_OK       1
#define DHT11_NONE     0
#define DHT11_ERROR    255

typedef struct
{
	uint8_t check_DHT11; 
	uint8_t RH_byte1; 
	uint8_t RH_byte2; 
	uint8_t Temp_byte1;
	uint8_t Temp_byte2; 
	uint8_t Checksum; 
	float Humidity; 
	float Temperature; 
} DHT11_handle_t;

void DHT11_Start(void);
uint8_t Check_Response(void);
uint8_t READ_Data(void);
uint8_t DHT11_ReadData(DHT11_handle_t *dht);

#endif

