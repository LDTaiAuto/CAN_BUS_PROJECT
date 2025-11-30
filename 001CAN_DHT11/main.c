#include "stm32f10x.h"
#include "gpio.h"
#include "delay.h"
#include "dht11.h"
#include "can.h"
#include "uart.h"
#include <stdio.h>
#include <string.h>

uint8_t txData[8];
uint8_t rxData[8];
uint32_t rxID;

uint8_t dht11_Enable = 0;     // Bien cho phep doc cam bien
DHT11_handle_t dht11;         // Bien luu du lieu cam bien

void GPIO_Config(void);
void EXTI_PB0(void);
void EXTI0_IRQHandler(void);
void TIM1_DHT11(uint32_t ms);
void TIM1_UP_IRQHandler(void);
void Read_DHT11(void);
void SYS_state(void);

// Cac trang thai he thong
typedef enum
{
    sys_OFF = 0,    // He thong tat
    sys_ON,         // He thong bat va dang hoat dong
    ARLAM           // Bao dong khi vuot nguong
} sys_State;

sys_State state = sys_OFF;    // Khoi tao he thong o trang thai OFF


// ======================== CAU HINH GPIO ===========================
void GPIO_Config(void)
{
    // LED PB12 - trang thai binh thuong
    GPIO_Init(GPIOB, 12, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);
    GPIO_WritePin(GPIOB, 12, RESET);

    // LED PB13 - trang thai bao dong
    GPIO_Init(GPIOB, 13, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);
    GPIO_WritePin(GPIOB, 13, RESET);

    // PC13 - LED debug (tren board bluepill)
    GPIO_Init(GPIOC, 13, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_GP_PP);
    GPIO_WritePin(GPIOC, 13, SET);
}


// ======================== CAU HINH NUT PB0 NGAT EXTI ===========================
void EXTI_PB0(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN; // Bat clock AFIO

    GPIO_Init(GPIOB, 0, GPIO_MODE_INPUT, GPIO_CNF_INPUT_PU_PD);
    GPIO_WritePin(GPIOB, 0, SET);       // Keo len

    AFIO->EXTICR[0] &= ~(0xF << 0);
    AFIO->EXTICR[0] |=  (0x1 << 0);     // Map PB0 vao EXTI0

    EXTI->IMR  |= (1 << 0);             // Cho phep ngat line 0
    EXTI->FTSR |= (1 << 0);             // Su dung canh xuong

    NVIC_EnableIRQ(EXTI0_IRQn);         // Bat ngat EXTI0
}


// ======================== CAU HINH TIMER 1 DOC DHT11 ===========================
void TIM1_DHT11(uint32_t ms)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    TIM1->PSC = 7200 - 1;               // 0.1ms
    TIM1->ARR = (10000 * ms) - 1;       // 1s neu ms = 1
    TIM1->DIER |= TIM_DIER_UIE;         // Bat interrupt
    TIM1->CR1  |= TIM_CR1_CEN;          // Bat timer

    NVIC_EnableIRQ(TIM1_UP_IRQn);       // Bat ngat update
}


// ======================== NGAT PB0 ===========================
void EXTI0_IRQHandler(void)
{
    if (EXTI->PR & (1 << 0))
    {
        Delay_Ms(20);                   // Chong nhieu
        if (GPIO_ReadPin(GPIOB, 0) == 0)
        {
            dht11_Enable = 1;           // Cho phep doc cam bien
            state = sys_ON;             // Bat he thong
        }

        EXTI->PR |= (1 << 0);           // Xoa co ngat
    }
}


// ======================== NGAT TIMER 1 ===========================
void TIM1_UP_IRQHandler(void)
{
    if (TIM1->SR & TIM_SR_UIF)
    {
        TIM1->SR &= ~TIM_SR_UIF;

        if (dht11_Enable)               // Chi doc cam bien khi duoc phep
            Read_DHT11();
    }
}


// ======================== DOC CAM BIEN DHT11 ===========================
void Read_DHT11(void)
{
    if (DHT11_ReadData(&dht11) == DHT11_OK)
    {
        uint8_t temp = (uint8_t)dht11.Temperature;
        uint8_t humi = (uint8_t)dht11.Humidity;

        txData[0] = temp;
        txData[1] = humi;

        if (temp > 30)
        {
            state = ARLAM;      // Nhiet do vuot nguong
            txData[2] = 'H';      // Gui canh bao
        }
        else
        {
            state = sys_ON;     // Binh thuong
            txData[2] = 'L';
        }

        char buf[32];
        sprintf(buf, "TX: T=%dC, H=%d%%\r\n", temp, humi);
        UART1_SendString(buf);

        CAN_Transmit(0x111, txData, 3); // Gui du lieu sang node khac
    }
}


// ======================== XU LY HE THONG ===========================
void SYS_state(void)
{
    switch (state)
    {
        case sys_OFF:
            GPIO_WritePin(GPIOB, 12, RESET);  // LED OFF
            GPIO_WritePin(GPIOB, 13, RESET);  // LED OFF
            break;

        case sys_ON:
            GPIO_WritePin(GPIOB, 12, SET);    // LED xanh bat
            break;

        case ARLAM:
            GPIO_TogglePin(GPIOB, 13);        // LED do nhay canh bao
            break;
    }
}


// ======================== HAM MAIN ===========================
int main(void)
{
    SystemInit();
    Delay_Init();
    GPIO_Config();
    EXTI_PB0();
    TIM1_DHT11(1);       // Doc cam bien moi 1 giay
    UART1_Init(9600);

    CAN_Init(0);
    CAN_Filter_Set(0, 0x000, 0x000, 0, 0);

    while (1)
    {
        SYS_state();    // Xu ly trang thai he thong

        if (CAN_Receive(0, &rxID, rxData))
        {
            // Neu nhan duoc lenh T -> tat he thong
            if (rxID == 0x110 && rxData[0] == 'T')
            {
                dht11_Enable = 0;                // Tat doc cam bien
                state = sys_OFF;                 // Tat he thong
                GPIO_WritePin(GPIOB, 12, RESET); // Tat LED normal
                GPIO_WritePin(GPIOB, 13, RESET); // Tat LED alarm

       
            }
        }
    }
}
