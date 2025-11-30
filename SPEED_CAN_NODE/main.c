#include "stm32f10x.h"
#include "gpio.h"
#include "delay.h"
#include "uart.h"
#include "can.h"
#include <stdio.h>
#include <string.h> 


// ============================ Define ===============================
#define 		FREQ_TIM2				1000000 
#define			PULSE_PER_REV   6 	
#define			LOW_SP					300 
#define			HIGH_SP					500 

// ===================== Khai bao bien toan cuc =======================
// ===== Tao xung HALL gia lap ============= 
volatile uint16_t PSC_val  = 7199;
volatile uint16_t ARR_val  = 277; 

/// ===================== Input Capture =============================
volatile uint32_t period = 0;
volatile uint8_t  isFirstCaptured = 0;
volatile uint16_t capture1 = 0, capture2 = 0;
volatile uint16_t freq = 0;
volatile uint16_t rpm  = 0;
volatile uint16_t enable_SP = 0 ; 

// =================== Bien CAN ============================= 
volatile uint8_t txData[8];
volatile uint8_t rxData[8];
volatile uint32_t rxID ;  


// ====== Enum : Dinh nghia trang thai cua nut nhan =========== 

typedef enum 
{
	BTN_NOT = 0,
	BTN_INC,			// PB0 
	BTN_DEC, 			// PB1
	BTN_EN, 			// PB10 
}btn_State_t ; 

btn_State_t btnState = BTN_NOT ; 

typedef enum 
{
	LOW_SP_ST = 0 , 
	OK_SP_ST ,
	HIGH_SP_ST,
	OFF_ST
}SP_state_t ; 

SP_state_t spState = OK_SP_ST ; 


// ======== Khai bao nguyen mau ham ================== 
void GPIO_Config(void); 
void EXTI_Btn_Init(void) ; 
void TIM4_HALL_Init(void); 
void Update_Freq(void); 
void TIM2_IC_Init(void) ;
void TIM1_Speed(uint32_t ms); 
void EXTI15_10_IRQHandler(void); 
void EXTI0_IRQHandler(void); 
void EXTI1_IRQHandler(void); 
void TIM2_IRQHandler(void); 
void TIM1_UP_IRQHandler(void) ; 
void check_ST (void) ; 
void sendRPM_CAN(uint16_t rpm, uint8_t state) ; 


	
void GPIO_Config(void)
{
    // Bat clock GPIOA, GPIOB, AFIO
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN |
                    RCC_APB2ENR_IOPAEN |
                    RCC_APB2ENR_IOPBEN;

    // PA0 – TIM2 Input Capture
    GPIO_Init(GPIOA, 0, GPIO_MODE_INPUT, GPIO_CNF_FLOATING);

    // PB0, PB1 –INC, DEC (pull - up) 
    GPIO_Init(GPIOB, 0, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PU_PD);
    GPIO_Init(GPIOB, 1, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PU_PD);

    // PB10 – Enable (pull - up)
    GPIO_Init(GPIOB, 10, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PU_PD);

    GPIO_WritePin(GPIOB, 0, SET);
    GPIO_WritePin(GPIOB, 1, SET);
    GPIO_WritePin(GPIOB, 10, SET);

    // LED PB12- 15
    GPIO_Init(GPIOB, 12, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);				// ENABLE_LED
    GPIO_Init(GPIOB, 13, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);				// LOW_LED
    GPIO_Init(GPIOB, 14, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);				// OK_LED
    GPIO_Init(GPIOB, 15, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);				// HIGH_LED

    // PB9 – PWM Output (TIM4 CH4)
    GPIO_Init(GPIOB, 9, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_AF_PP);
}

// ================== Cau hinh ngat ngoai PB0, PB1, PB10 ==================
void EXTI_Btn_Init(void)
{
    
    AFIO->EXTICR[0] &= ~((0xFu << 0) | (0xF << 4));
    AFIO->EXTICR[0] |=  (0x1 << 0) | (0x1 << 4);

    AFIO->EXTICR[2] &= ~(0xFu << 8);
    AFIO->EXTICR[2] |=  (0x1 << 8);

    // Cho phep ngay line 0, 1, 10 
    EXTI->IMR  |= (1 << 0) | (1 << 1) | (1 << 10);

    // Chon ngat xung canh xuong 
    EXTI->FTSR |= (1 << 0) | (1 << 1) | (1 << 10);

    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI1_IRQn);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

// ================== UPDATE PWM FREQUENCY ==================
void Update_Freq(void)
{
    TIM4->PSC  = PSC_val;
    TIM4->ARR  = ARR_val;
    TIM4->CCR4 = ARR_val / 2;  // Duty 50%
    TIM4->EGR  = TIM_EGR_UG;
}

// ================== TIM4 PWM ==================
void TIM4_HALL_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;

    Update_Freq();

    //CH4 PWM Mode 1
    TIM4->CCMR2 &= ~(7 << 12);
    TIM4->CCMR2 |=  (6 << 12);
    TIM4->CCMR2 |= TIM_CCMR2_OC4PE;

    TIM4->CR1 |= TIM_CR1_ARPE;
    TIM4->CCER |= TIM_CCER_CC4E;
//  TIM4->CR1 |= TIM_CR1_CEN;
}
// ================== TIM2 INPUT CAPTURE ==================
void TIM2_IC_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    TIM2->PSC = 72 - 1;
    TIM2->ARR = 0xFFFF;

    TIM2->CCMR1 &= ~(TIM_CCMR1_CC1S);
    TIM2->CCMR1 |=  (TIM_CCMR1_CC1S_0);

    TIM2->CCER &= ~(TIM_CCER_CC1P);
    TIM2->CCER |=  (TIM_CCER_CC1E);

    TIM2->DIER |= TIM_DIER_CC1IE;

    NVIC_EnableIRQ(TIM2_IRQn);
		
//    TIM2->CR1 |= TIM_CR1_CEN;
}

void TIM1_Speed(uint32_t ms)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    TIM1->PSC = 7200 - 1;           // 0.1ms
    TIM1->ARR = (10000 * ms) - 1;   // 1s neu ms = 1
    TIM1->DIER |= TIM_DIER_UIE;
    TIM1->CR1  |= TIM_CR1_CEN;
    NVIC_EnableIRQ(TIM1_UP_IRQn);
}

// ================== ISR: PB0 (INC) ==================
void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & (1 << 0))
    {
        Delay_Ms(20);
        if (GPIO_ReadPin(GPIOB, 0) == 0)
        {
            btnState = BTN_INC;
            if (ARR_val > 150)
            {
                ARR_val -= 10;
                Update_Freq();
            }
        }
        EXTI->PR |= (1 << 0);
    }
}

// ================== ISR: PB10 (ENABLE SEND RPM) ==================
void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & (1 << 10))
    {
        Delay_Ms(20);
        if (GPIO_ReadPin(GPIOB, 10) == 0)
        {
						TIM2->CR1 |= TIM_CR1_CEN;  // bat dau dem 
						TIM4->CR1 |= TIM_CR1_CEN; //
            btnState = BTN_EN;
						enable_SP = 1 ; 
            GPIO_WritePin(GPIOB, 12, SET);
        }
        EXTI->PR |= (1 << 10);
    }
}

// ================== ISR: PB1 (DEC) ==================
void EXTI1_IRQHandler(void)
{
    if (EXTI->PR & (1 << 1))
    {
        Delay_Ms(20);
        if (GPIO_ReadPin(GPIOB, 1) == 0)
        {
            btnState = BTN_DEC;
            if (ARR_val < 1000)
            {
                ARR_val += 10;
                Update_Freq();
            }
        }
        EXTI->PR |= (1 << 1);
    }
}


void check_ST (void)
{
	if (rpm >= HIGH_SP) 		// vuot nguong HIGH
	{
		spState = HIGH_SP_ST ; 
	}
	else if (rpm <= LOW_SP)
	{
		spState = LOW_SP_ST ; 
	}
	else 
	{
		spState = OK_SP_ST ; 
	}
	switch(spState)
	{
		case LOW_SP_ST: 
				GPIO_WritePin(GPIOB, 13, SET) ; 
				GPIO_WritePin(GPIOB, 14, RESET) ; 
				GPIO_WritePin(GPIOB, 15, RESET) ; 
			
		break;
		case OK_SP_ST: 
					GPIO_WritePin(GPIOB, 13, RESET) ; 
					GPIO_WritePin(GPIOB, 14, SET) ; 
					GPIO_WritePin(GPIOB, 15, RESET) ; 
		break; 
		case HIGH_SP_ST: 
					GPIO_WritePin(GPIOB, 13, RESET) ; 
					GPIO_WritePin(GPIOB, 14, RESET) ; 
					GPIO_WritePin(GPIOB, 15, SET) ; 
		break; 
		case OFF_ST: 
					GPIO_WritePin(GPIOB, 12, RESET) ;
					GPIO_WritePin(GPIOB, 13, RESET) ; 
					GPIO_WritePin(GPIOB, 14, RESET) ; 
					GPIO_WritePin(GPIOB, 15, RESET) ; 
		break; 
		
	}

	
}
void TIM2_IRQHandler(void)
{
	if (TIM2 -> SR & TIM_SR_CC1IF)
	{
		uint16_t captured = TIM2 -> CCR1 ; 
		if(!isFirstCaptured) 
		{
			capture1 = captured ; 
			isFirstCaptured = 1 ; 
		}
		else 
		{
			capture2 = captured ; 
			if(capture2 > capture1)			// Khi Timer2 chua tran 
			{
				period = capture2 - capture1 ; 
			}
			else 
			{
				period = (0xFFFF - capture1 + capture2);
			}	
			// tinh tan so 
			if (period != 0)
			{
				freq = FREQ_TIM2 / period ;  
				rpm = (60 * freq) / PULSE_PER_REV ; 	
				
				//check ST
					if(enable_SP){
							check_ST();
					}
				
				
			}
			isFirstCaptured = 0 ; 
		}
	}
}

void sendRPM_CAN(uint16_t rpm, uint8_t state)
{
	txData[1] = (rpm >> 8) & 0xFF;
  txData[2] = rpm & 0xFF;
	
	switch(state)
	{
		case LOW_SP_ST: 
			txData[0] = 'L' ;
		break;
		case OK_SP_ST: 
			txData[0] = 'O' ; 
		break; 
		case HIGH_SP_ST: 
			txData[0] = 'H' ; 
		break; 
	}
	
	CAN_Transmit(0x112,txData, 3) ; 
}


void TIM1_UP_IRQHandler(void)
{
    if (TIM1->SR & TIM_SR_UIF)
    {
        TIM1->SR &= ~TIM_SR_UIF;
			
        if (enable_SP)
				{
						sendRPM_CAN( rpm,  spState);
            char buf[32];
            sprintf(buf, "RPM = %d\r\n", rpm) ;
            UART1_SendString(buf);
				} 
    }
}

int main ()
{
		SystemInit();
    Delay_Init();
    GPIO_Config();
    EXTI_Btn_Init();
    TIM4_HALL_Init();
    TIM2_IC_Init();
		TIM1_Speed(1) ; 
    UART1_Init(9600);
    CAN_Init(0);
		CAN_Filter_Set(0, 0x000, 0x000, 0, 0); 
	
		
	
		while(1)
		{
			 if (CAN_Receive(0, &rxID, rxData))
			 {
					if(rxID == 0x110 && rxData[0] == 'S')
					{
						enable_SP = 0 ; 
						GPIO_WritePin(GPIOB, 12, RESET) ;
						GPIO_WritePin(GPIOB, 13, RESET) ; 
						GPIO_WritePin(GPIOB, 14, RESET) ; 
						GPIO_WritePin(GPIOB, 15, RESET) ; 
						char buf[32];
            sprintf(buf, "%c\r\n", rxData[0]);
            UART1_SendString(buf);
					
					}
			 
			 }
		
		}

}

