#include "uart.h"

// ================== KHOI TAO UART1 ==================
void UART1_Init(uint32_t baudrate)
{
    // Bat clock cho GPIOA va USART1
    RCC->APB2ENR |= (1 << 2);    // IOPAEN = 1 (GPIOA)
    RCC->APB2ENR |= (1 << 14);   // USART1EN = 1 (bat UART1)

    // Cau hinh chan PA9 (TX) o che do AF Push-Pull, toc do 50MHz
    GPIOA->CRH &= ~(0xF << 4);   // Xoa cau hinh cu
    GPIOA->CRH |=  (0xB << 4);   // CNF9=10 (AF push-pull), MODE9=11 (50MHz)

    // Cau hinh chan PA10 (RX) o che do input floating
    GPIOA->CRH &= ~(0xF << 8);
    GPIOA->CRH |=  (0x4 << 8);   // CNF10=01 (floating input), MODE10=00

    // Cau hinh toc do baud
    // Cong thuc: USARTDIV = Fclk / (16 * Baudrate)
    uint32_t USARTDIV = 72000000 / (16 * baudrate);
    uint32_t Fraction = ((72000000 % (16 * baudrate)) * 16) / (16 * baudrate);
    USART1->BRR = (USARTDIV << 4) | (Fraction & 0xF);

    // Bat UART1, cho phep truyen va nhan
    USART1->CR1 |= (1 << 13);  // UE = 1 (Enable USART)
    USART1->CR1 |= (1 << 3);   // TE = 1 (Enable transmit)
    USART1->CR1 |= (1 << 2);   // RE = 1 (Enable receive)
}

// ================== GUI 1 KY TU ==================
void UART1_SendChar(char c)
{
    // Cho den khi bo dem truyen trong (TXE = 1)
    while (!(USART1->SR & (1 << 7)));
    USART1->DR = c; // Ghi du lieu vao thanh ghi truyen
}

// ================== GUI CHUOI KY TU ==================
void UART1_SendString(const char *str)
{
    // Lap lai den khi gap ky tu ket thuc '\0'
    while (*str)
    {
        UART1_SendChar(*str++);
    }
}

// ================== NHAN 1 KY TU ==================
char UART1_GetChar(void)
{
    // Cho den khi co du lieu trong bo dem nhan (RXNE = 1)
    while (!(USART1->SR & (1 << 5)));
    return USART1->DR; // Tra ve ky tu nhan duoc
}

// ================== KIEM TRA DU LIEU NHAN ==================
uint8_t UART1_Available(void)
{
    // Tra ve 1 neu co du lieu (RXNE=1), nguoc lai tra ve 0
    return (USART1->SR & (1 << 5)) ? 1 : 0;
}

// ================== HAM MPRINT (TUONG TU PRINTF) ==================
void mPrint(const char *format, ...)
{
    char buff[100];   // Bo dem tam de luu chuoi dinh dang
    va_list args;
    va_start(args, format);

    // Tao chuoi tu dinh dang printf
    int len = vsnprintf(buff, sizeof(buff), format, args);
    va_end(args);

    // Neu chuoi hop le thi gui tung ky tu
    if (len > 0)
    {
        for (int i = 0; i < len; i++)
        {
            UART1_SendChar(buff[i]);
        }
    }
}

