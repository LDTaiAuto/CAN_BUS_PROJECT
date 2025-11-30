#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"
#include <stdint.h>

/**
 * @brief  Initialize SysTick for delay functions
 *         (using CPU clock, no interrupt)
 * @note   Should be called once at startup.
 */
void Delay_Init(void);

/**
 * @brief  Delay in microseconds
 * @param  us: number of microseconds to delay
 */
void Delay_Us(uint32_t us);

/**
 * @brief  Delay in milliseconds
 * @param  ms: number of milliseconds to delay
 */
void Delay_Ms(uint32_t ms);


void TIM1_DHT11(uint32_t ms) ; 

#endif /* __DELAY_H */

