#ifndef __UART_H
#define __UART_H

#include "stm32f10x.h"
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>

// ================== CAC HANG DINH NGHIA ==================
#define UART1_TX_PIN     9     // Chan PA9 - TX
#define UART1_RX_PIN     10    // Chan PA10 - RX

// ================== NGUYEN MAU CAC HAM ==================

// Khoi tao UART1 voi toc do baud tuy chon (vd: 9600)
void UART1_Init(uint32_t baudrate);

// Gui 1 ky tu qua UART1
void UART1_SendChar(char c);

// Gui mot chuoi ky tu (ket thuc bang '\0')
void UART1_SendString(const char *str);

// Nhan 1 ky tu tu UART1 (cho den khi co du lieu)
char UART1_GetChar(void);

// Kiem tra xem co du lieu nhan chua
uint8_t UART1_Available(void);

// Ham in giong printf (debug qua UART)
void mPrint(const char *format, ...);

#endif

