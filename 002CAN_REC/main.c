#include "stm32f10x.h"
#include "gpio.h"
#include "delay.h"
#include "can.h"
#include "uart.h"
#include "lcd_i2c.h"
#include <stdio.h>
#include <string.h>

uint8_t txData[8];
uint8_t rxData[8];
uint32_t rxID;
uint8_t dht_send_enable = 0 ; 
uint8_t sp_send_enable = 0 ; 
uint8_t temp_RX = 0, humi_RX = 0, state_DHT = 0;
uint16_t rpm_RX = 0, state_SP = 0 ; 



void GPIO_Config(void); 
void EXTI_Btn_Init(void);

void EXTI0_IRQHandler(void);
void EXTI1_IRQHandler(void);
void EXTI15_10_IRQHandler(void);

void TIM1_SEND(uint32_t ms);
void TIM1_UP_IRQHandler(void);

typedef enum
{
    BTN_NOT = 0,
    BTN_MODE_SP,
    BTN_MODE_DHT,
    BTN_EN_REC
} btnState_t;

btnState_t btnState = BTN_NOT;


// ================== GPIO CONFIG ==================
void GPIO_Config(void)
{
    // PB0
    GPIO_Init(GPIOB, 0, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PU_PD);
    GPIO_WritePin(GPIOB, 0, SET);

    // PB1
    GPIO_Init(GPIOB, 1, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PU_PD);
    GPIO_WritePin(GPIOB, 1, SET);

    // PB10
    GPIO_Init(GPIOB, 10, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PU_PD);
    GPIO_WritePin(GPIOB, 10, SET);

    // PC13,14,15 OUTPUT
    GPIO_Init(GPIOC, 13, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);
    GPIO_Init(GPIOC, 14, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);
    GPIO_Init(GPIOC, 15, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);

    GPIO_WritePin(GPIOC, 13, RESET);
    GPIO_WritePin(GPIOC, 14, RESET);
    GPIO_WritePin(GPIOC, 15, RESET);
}


// ================== EXTI CONFIG ==================
void EXTI_Btn_Init(void)
{
    // *** FIX QUAN TR?NG: B?T CLOCK AFIO ***
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;   // <---- S?A L?I

    // Map PB0 vào EXTI0, PB1 vào EXTI1
    AFIO->EXTICR[0] &= ~((0xF << 0) | (0xF << 4)); 
    AFIO->EXTICR[0] |=  (0x1 << 0) | (0x1 << 4);   // Port B

    // Map PB10 vào EXTI10
    AFIO->EXTICR[2] &= ~(0xF << 8);
    AFIO->EXTICR[2] |=  (0x1 << 8);

    // Enable interrupt line
    EXTI->IMR  |= (1 << 0) | (1 << 1) | (1 << 10);

    // Falling edge trigger
    EXTI->FTSR |= (1 << 0) | (1 << 1) | (1 << 10);

    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI1_IRQn);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}


// ================== ISR PB0 ==================
void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & (1 << 0))
    {
        Delay_Ms(20);
        if (GPIO_ReadPin(GPIOB, 0) == 0)
            btnState = BTN_EN_REC;

        EXTI->PR |= (1 << 0);
    }
}

// ================== ISR PB1 ==================
void EXTI1_IRQHandler(void)
{
    if (EXTI->PR & (1 << 1))
    {
        Delay_Ms(20);
        if (GPIO_ReadPin(GPIOB, 1) == 0)
        {
            dht_send_enable ^= 1;   // toggle 0 <-> 1

            if (dht_send_enable)
            {
                btnState = BTN_MODE_DHT;
                GPIO_WritePin(GPIOC, 14, SET);   // LED bao gui bat
            }
            else
            {
                btnState = BTN_NOT;
                GPIO_WritePin(GPIOC, 14, RESET); // LED tat khi khong gui
            }
        }

        EXTI->PR |= (1 << 1);
    }
}


// ================== ISR PB10 ==================
void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & (1 << 10))
    {
        Delay_Ms(20);
         if (GPIO_ReadPin(GPIOB, 10) == 0)
        {
            sp_send_enable ^= 1;   // toggle 0 <-> 1

            if (sp_send_enable)
            {
                btnState = BTN_MODE_SP;
                GPIO_WritePin(GPIOC, 15, SET);   // LED bao gui bat
            }
            else
            {
                btnState = BTN_NOT;
                GPIO_WritePin(GPIOC, 15, RESET); // LED tat khi khong gui
            }
        }

        EXTI->PR |= (1 << 10);
    }
}


// ================== TIMER ==================
void TIM1_SEND(uint32_t ms)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    TIM1->PSC = 7200 - 1;          // 0.1ms
    TIM1->ARR = (10000 * ms) - 1;  // 1s n?u ms = 1

    TIM1->DIER |= TIM_DIER_UIE;
    TIM1->CR1  |= TIM_CR1_CEN;

    NVIC_EnableIRQ(TIM1_UP_IRQn);
}

void TIM1_UP_IRQHandler(void)
{
    if (TIM1->SR & TIM_SR_UIF)
    {
        TIM1->SR &= ~TIM_SR_UIF;
				if (dht_send_enable)
				{
						txData[0] = 'T';
						CAN_Transmit(0x110, txData, 1);
				}
				if(sp_send_enable)
				{
						txData[0] = 'S' ; 
						CAN_Transmit(0x110, txData, 1);
				}

    }
}


// ================== MAIN ==================
int main(void)
{
    SystemInit();
    Delay_Init();
    UART1_Init(9600);

    GPIO_Config();
    EXTI_Btn_Init();       
    CAN_Init(0);
		lcd_init();
    lcd_clear();
    lcd_goto(0, 0);
    CAN_Filter_Set(0, 0x111, 0x112, 1, 0);

    TIM1_SEND(1);

		lcd_goto(0, 0);
    lcd_puts("HT GIAM SAT & DK");

    lcd_goto(1, 2);
    lcd_puts("CAN PROTOCOL ") ;
	
		
    while(1)
    {
        if (CAN_Receive(0, &rxID, rxData))
        {
            if (rxID == 0x111)
            {

                 temp_RX = rxData[0];
                 humi_RX = rxData[1];
								state_DHT = rxData[2] ; 
								
//                char buf[32];
//                sprintf(buf, "T=%dC H=%d%% %d", temp, humi, rxData[2]);
//								lcd_clear();
//								lcd_goto(0, 0); 
//								lcd_puts(buf) ; 
//							
//                UART1_SendString(buf);
            }

            if (rxID == 0x112)
            {
								
								state_SP = rxData[0] ;
								rpm_RX = ((rxData[1] << 8) | rxData[2]);

//                char buf[32];
//                sprintf(buf, "RPM = %d %c", rpm_RX, rxData[0]);
//							
//								lcd_clear();
//								lcd_goto(1, 0); 
//								lcd_puts(buf) ;
//                UART1_SendString(buf);
            }
						lcd_clear();

							char line1[16];
							sprintf(line1, "T=%dC H=%d%% %c", temp_RX, humi_RX, state_DHT);
							lcd_goto(0, 0);
							lcd_puts(line1);

							char line2[16];
							sprintf(line2, "SP=%d RPM %c", rpm_RX, state_SP);
							lcd_goto(1, 0);
							lcd_puts(line2);
        }
				
			if (btnState == BTN_MODE_DHT)
			{
				lcd_goto(0, 0); 
				lcd_puts("                "); 
				lcd_goto(0, 0); 
				 temp_RX = 0, humi_RX = 0, state_DHT = 0;

				lcd_puts("DHT node da tat") ; 
			}
			if(btnState == BTN_MODE_SP)
			{
				 rpm_RX = 0, state_SP = 0 ; 
				lcd_goto(1, 0); 
				lcd_puts("                "); 
				lcd_goto(1, 0); 
				lcd_puts("SP node da tat") ; 
			}
			if (state_DHT == 'H' || state_SP == 'H')
			{
				GPIO_TogglePin(GPIOC, 13); 
				Delay_Ms (100 ); 
			}
				

        Delay_Ms(100);
    }
}
