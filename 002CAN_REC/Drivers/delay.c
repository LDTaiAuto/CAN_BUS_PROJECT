#include "delay.h"

static uint32_t fac_us = 0;  // Scale factor for microseconds

void Delay_Init(void)
{
    // SysTick uses HCLK as source
    SysTick->CTRL = 0;
    fac_us = SystemCoreClock / 1000000;  // Example: 72 MHz / 1e6 = 72
}

void Delay_Us(uint32_t us)
{
    uint32_t temp;
    SysTick->LOAD = us * fac_us;   // Set reload value
    SysTick->VAL  = 0;             // Clear counter
    SysTick->CTRL = 5;             // ENABLE + CLKSOURCE (HCLK)
    
    do {
        temp = SysTick->CTRL;
    } while ((temp & 0x01) && !(temp & (1 << 16)));  // Wait COUNTFLAG
    
    SysTick->CTRL = 0;  // Stop timer
    SysTick->VAL  = 0;
}

void Delay_Ms(uint32_t ms)
{
    while(ms--)
        Delay_Us(1000);
}

void TIM1_DHT11(uint32_t ms)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    TIM1->PSC = 7200 - 1;           // 0.1ms
    TIM1->ARR = (10000 * ms) - 1;   // 1s n?u ms = 1
    TIM1->DIER |= TIM_DIER_UIE;
    TIM1->CR1  |= TIM_CR1_CEN;
    NVIC_EnableIRQ(TIM1_UP_IRQn);
}