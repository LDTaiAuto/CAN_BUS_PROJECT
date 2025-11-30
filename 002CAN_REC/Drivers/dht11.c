#include "dht11.h"

void DHT11_Start(void)
{
	// Set pin output 
	GPIO_Init(DHT11_PORT, DHT11_PIN, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP); 
	GPIO_WritePin(DHT11_PORT, DHT11_PIN, RESET);     // pull low 18ms
	Delay_Ms(18);
	
	// Set pin input (pull-up)
	GPIO_Init(DHT11_PORT, DHT11_PIN, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PU_PD);
	GPIO_WritePin(DHT11_PORT, DHT11_PIN, SET);
}

uint8_t Check_Response(void)
{
	uint8_t Response = 0;
	Delay_Us(40);
	
	if (!GPIO_ReadPin(DHT11_PORT, DHT11_PIN)) // DHT pulls low
	{
		Delay_Us(80);
		if (GPIO_ReadPin(DHT11_PORT, DHT11_PIN)) 
			Response = DHT11_OK;
		else 
			Response = DHT11_NONE;
	}
	
	while (GPIO_ReadPin(DHT11_PORT, DHT11_PIN)); // wait till pin low
	
	return Response;
}
uint8_t READ_Data(void)
{
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		while (!GPIO_ReadPin(DHT11_PORT, DHT11_PIN)); // wait for high
		Delay_Us(40);
		
		if (!GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
			i &= ~(1 << (7 - j)); // write 0
		else 
			i |= (1 << (7 - j));  // write 1
		
		while (GPIO_ReadPin(DHT11_PORT, DHT11_PIN)); // wait for low
	}
	return i;
}

uint8_t DHT11_ReadData(DHT11_handle_t *dht)
{
	DHT11_Start();
	uint8_t check = Check_Response();
	
	if (check != DHT11_OK)
	{
		dht->check_DHT11 = DHT11_NONE;
		return DHT11_NONE;
	}
	
	dht->RH_byte1   = READ_Data();
	dht->RH_byte2   = READ_Data();
	dht->Temp_byte1 = READ_Data();
	dht->Temp_byte2 = READ_Data();
	dht->Checksum   = READ_Data();
	
	uint8_t sum = dht->RH_byte1 + dht->RH_byte2 + dht->Temp_byte1 + dht->Temp_byte2;
	if (sum != dht->Checksum)
	{
		dht->check_DHT11 = DHT11_ERROR;
		return DHT11_ERROR;
	}
	
	dht->Humidity    = dht->RH_byte1 + (dht->RH_byte2 / 10.0f);
	dht->Temperature = dht->Temp_byte1 + (dht->Temp_byte2 / 10.0f);
	dht->check_DHT11 = DHT11_OK;
	
	return DHT11_OK;
}
