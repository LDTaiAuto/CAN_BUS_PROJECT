#ifndef CAN_H_ 
#define CAN_H_ 

#include "stm32f10x.h" 
#include "gpio.h" 
#include "delay.h"

#define 			CAN_PORT					GPIOA 
#define				CAN_RX_Pin				11 
#define				CAN_TX_Pin				12 

// Frame truyen 
typedef struct 
{
	uint32_t StdID ; 		// Standard ID (11 bit)
	uint8_t DLC ; 			// Data length (0-8) 
	uint8_t Data[8] ; 	// Data byte 
}CAN_Message_t ; 


// Ham Init CAN - 500 kbps 
void CAN_Init(uint8_t testMode) ; 

// Ham truyen CAN 
uint8_t CAN_Transmit (uint32_t StdID, uint8_t *data, uint8_t len);
//Ham nhan CAN  
uint8_t CAN_Receive(uint8_t fifo, uint32_t *StdID, uint8_t *data) ; 
// Cau hinh Filter Bank 
void CAN_Filter_Set(uint8_t bank, uint32_t id1, uint32_t id2, uint8_t mode, uint8_t fifo); 
// Cau hinh ngat CAN 
void CAN_Interrupt_Init(void); 





#endif
