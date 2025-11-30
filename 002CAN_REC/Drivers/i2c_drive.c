// i2c_drive.c
#include "i2c_drive.h"

// B?n dã có dâu dó:
extern void GPIO_Init(GPIO_TypeDef *GPIOx, uint8_t pin, uint8_t mode, uint8_t cnf);

// Mode/CNF b?n t? define nhu trong project cu
// ví d?:
// #define GPIO_MODE_OUTPUT_50MHz   0x3
// #define GPIO_CNF_AF_OD           0x3

void i2c_init(uint8_t i2c, uint16_t ccr_value)
{
    // B?t clock AFIO + GPIOB
    RCC->APB2ENR |= (1 << 0); // AFIO
    RCC->APB2ENR |= (1 << 3); // GPIOB

    if (i2c == 1)
    {
        // B?t clock I2C1 (bit 21)
        RCC->APB1ENR |= (1 << 21);

        // PB6 = SCL, PB7 = SDA, Alternate function open-drain 50MHz
        GPIO_Init(GPIOB, 6, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_AF_OD);
        GPIO_Init(GPIOB, 7, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_AF_OD);

        // Reset I2C1
        I2C1->CR1 |= I2C_CR1_SWRST;
        I2C1->CR1 &= ~I2C_CR1_SWRST;

        // PCLK1 = 8 MHz
        I2C1->CR2 = 8;           // Freq in MHz
        I2C1->CCR = ccr_value;   // 100kHz: ccr_value = 40 v?i PCLK1=8MHz
        I2C1->TRISE = 9;         // 8 + 1 theo datasheet

        // Enable I2C
        I2C1->CR1 |= I2C_CR1_PE;
    }
    else if (i2c == 2)
    {
        // B?t clock I2C2 (bit 22)
        RCC->APB1ENR |= (1 << 22);

        // PB10 = SCL, PB11 = SDA
        GPIO_Init(GPIOB, 10, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_AF_OD);
        GPIO_Init(GPIOB, 11, GPIO_MODE_OUTPUT_50MHz, GPIO_CNF_AF_OD);

        I2C2->CR1 |= I2C_CR1_SWRST;
        I2C2->CR1 &= ~I2C_CR1_SWRST;

        I2C2->CR2 = 8;
        I2C2->CCR = ccr_value;
        I2C2->TRISE = 9;

        I2C2->CR1 |= I2C_CR1_PE;
    }
}

void i2c_start(uint8_t i2c)
{
    if (i2c == 1)
    {
        // Ch? bus r?nh (BUSY clear)
        while (I2C1->SR2 & I2C_SR2_BUSY) {}

        I2C1->CR1 |= I2C_CR1_START;
        while (!(I2C1->SR1 & I2C_SR1_SB)) {} // Start bit generated
    }
    else if (i2c == 2)
    {
        while (I2C2->SR2 & I2C_SR2_BUSY) {}

        I2C2->CR1 |= I2C_CR1_START;
        while (!(I2C2->SR1 & I2C_SR1_SB)) {}
    }
}

void i2c_add(uint8_t i2c, uint8_t address_7bit, uint8_t RW)
{
    volatile uint32_t tmp;

    uint8_t addr = (address_7bit << 1) | (RW & 0x1);

    if (i2c == 1)
    {
        I2C1->DR = addr;
        while (!(I2C1->SR1 & I2C_SR1_ADDR)) {}

        tmp = I2C1->SR1;
        tmp = I2C1->SR2;
        (void)tmp;
    }
    else if (i2c == 2)
    {
        I2C2->DR = addr;
        while (!(I2C2->SR1 & I2C_SR1_ADDR)) {}

        tmp = I2C2->SR1;
        tmp = I2C2->SR2;
        (void)tmp;
    }
}

void i2c_data(uint8_t i2c, uint8_t data)
{
    if (i2c == 1)
    {
        while (!(I2C1->SR1 & I2C_SR1_TXE)) {}
        I2C1->DR = data;
        while (!(I2C1->SR1 & I2C_SR1_TXE)) {}
    }
    else if (i2c == 2)
    {
        while (!(I2C2->SR1 & I2C_SR1_TXE)) {}
        I2C2->DR = data;
        while (!(I2C2->SR1 & I2C_SR1_TXE)) {}
    }
}

void i2c_stop(uint8_t i2c)
{
    if (i2c == 1)
    {
        I2C1->CR1 |= I2C_CR1_STOP;
    }
    else if (i2c == 2)
    {
        I2C2->CR1 |= I2C_CR1_STOP;
    }
}

void i2c_write_bytes(uint8_t i2c, uint8_t address_7bit, uint8_t *data, uint16_t len)
{
    uint16_t i;

    i2c_start(i2c);
    i2c_add(i2c, address_7bit, 0); // Write

    for (i = 0; i < len; i++)
    {
        i2c_data(i2c, data[i]);
    }

    i2c_stop(i2c);
}
