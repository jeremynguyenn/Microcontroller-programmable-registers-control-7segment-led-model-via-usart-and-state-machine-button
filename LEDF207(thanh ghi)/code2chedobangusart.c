/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * This program is written at the register level for the STM32F203VCT6 to
  * handle USART2 communication, timer-based operations, and LED display.
  * 
  ******************************************************************************
  */
/* USER CODE END Header */

#include "stm32f2xx.h"
#include "main.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// Define segments for LED display
unsigned char position[5] = {0x08, 0x10, 0x20, 0x40, 0x80}; // Corresponds to each LED position
unsigned char number[10] = {0xAF, 0xA0, 0x6E, 0xEA, 0xE1, 0xCB, 0xCF, 0xA2, 0xEF, 0xEB}; // Numbers 0-9
unsigned char two_dot = 0x40;
unsigned char data165 = 0xFF; 

// Global variables
volatile uint8_t mode = 0; // Mode switch: 0 for clock, 1 for counting
volatile uint8_t seconds = 0;
volatile uint8_t minutes = 0;
volatile uint8_t count = 0;

//mới
uint16_t second = 0;
uint16_t mili_sec = 0;
uint8_t phut=0;
uint8_t giay=0;
uint8_t disp[5];
uint32_t set_number = 0;
uint32_t alarm_number_from_terminal = 0;
char buffer[50];
char data_rx[5];
uint8_t count_rx = 0;
char uart_mm[3];
char uart_ss[3];
uint8_t mm=0;
uint8_t ss=0;


static void MX_GPIO_Init(void);
void SystemClock_Config(void);
void GPIO_Init(void);
void Clock_Init(void);
void sendPulse(void);
void data_74_decode(unsigned char data);
void displayLED(uint32_t numbers);
void delay(uint16_t time);
void read_74HC165_Data(void);
void USART2_Init(void);
void Timer2_Init(void);
void Timer3_Init(void);
void sendDataToLED(uint8_t pos, uint8_t data);
void displayClock(void);
void displayCount(void);
void buzzerAlert(void);

void USART2_IRQHandler(void);
void USART2_sendChar(char data);
void USART2_sendString(char *string);
void TIM2_IRQHandler(void);
void TIM3_IRQHandler(void);

int main(void)
{
    SystemClock_Config();
    GPIO_Init();
    USART2_Init();
    Timer2_Init();
    Timer3_Init();

    while (1)
    {
        if (mode == 0)
        {
            displayClock();
        }
        else
        {
            displayCount();
            if (count > 70)
            {
                buzzerAlert();
            }
        }
    }
}

void SystemClock_Config(void)
{
    RCC->CR |= RCC_CR_HSION; // Enable HSI
    while (!(RCC->CR & RCC_CR_HSIRDY)); // Wait for HSI ready
    RCC->CFGR = 0; // Use HSI as system clock
    RCC->CFGR |= RCC_CFGR_SW_HSI;
    SystemCoreClockUpdate();
}

void GPIO_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPEEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN; // Enable GPIOE and GPIOB clocks

    // Configure GPIOE for buzzer (PE3)
    GPIOE->CRL &= ~(GPIO_CRL_MODE3 | GPIO_CRL_CNF3);
    GPIOE->CRL |= GPIO_CRL_MODE3_0; // Output, 10 MHz

    // Configure GPIOB for LED data and position
    GPIOB->CRL = 0x33333333; // PB[0:7] as output, 10 MHz, Push-pull
    GPIOB->CRH = 0x33333333; // PB[8:15] as output, 10 MHz, Push-pull

    // Reset GPIO state
    GPIOE->ODR &= ~(1 << 3); // Buzzer off
    GPIOB->ODR = 0xFFFF; // All LEDs off
}

void USART2_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN; // Enable USART2 clock
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;  // Enable GPIOA clock

    // Configure PA2 (TX) and PA3 (RX)
    GPIOA->CRL &= ~(GPIO_CRL_MODE2 | GPIO_CRL_CNF2 | GPIO_CRL_MODE3 | GPIO_CRL_CNF3);
    GPIOA->CRL |= GPIO_CRL_MODE2_1 | GPIO_CRL_CNF2_1; // PA2: Alternate function output
    GPIOA->CRL |= GPIO_CRL_CNF3_0;                   // PA3: Input with pull-up

    // Configure USART2
    USART2->BRR = 0x138; // Baud rate 9600 @ 8 MHz
    USART2->CR1 |= USART_CR1_UE | USART_CR1_RE | USART_CR1_TE | USART_CR1_RXNEIE; // Enable USART2, RX, TX, RXNE interrupt

    NVIC_EnableIRQ(USART2_IRQn);
}

void Timer2_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; // Enable TIM2 clock

    TIM2->PSC = 7999; // Prescaler for 1 ms tick
    TIM2->ARR = 999;  // 1 second
    TIM2->DIER |= TIM_DIER_UIE; // Enable update interrupt
    TIM2->CR1 |= TIM_CR1_CEN;   // Start TIM2

    NVIC_EnableIRQ(TIM2_IRQn);
}

void Timer3_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; // Enable TIM3 clock

    TIM3->PSC = 7999; // Prescaler for 1 ms tick
    TIM3->ARR = 199;  // 200 ms
    TIM3->DIER |= TIM_DIER_UIE; // Enable update interrupt
    NVIC_EnableIRQ(TIM3_IRQn);
}

void sendDataToLED(uint8_t pos, uint8_t data)
{
    GPIOB->ODR = (position[pos] << 8) | data;
}

void displayClock(void)
{
    sendDataToLED(4, number[minutes / 10]);
    sendDataToLED(3, number[minutes % 10]);
    sendDataToLED(2, 0x40); // Colon
    sendDataToLED(1, number[seconds / 10]);
    sendDataToLED(0, number[seconds % 10]);
}

void displayCount(void)
{
    sendDataToLED(1, number[count / 10]);
    sendDataToLED(0, number[count % 10]);
}

void buzzerAlert(void)
{
    GPIOE->ODR |= (1 << 3); // Turn on buzzer
}

void USART2_IRQHandler(void)
{
    if (USART2->SR & USART_SR_RXNE) // If data received
    {
        char received = USART2->DR;
        if (received == 'A')
        {
            mode = 0;
            TIM2->CR1 |= TIM_CR1_CEN;  // Start TIM2
            TIM3->CR1 &= ~TIM_CR1_CEN; // Stop TIM3
        }
        else if (received == 'B')
        {
            mode = 1;
            TIM2->CR1 &= ~TIM_CR1_CEN; // Stop TIM2
            TIM3->CR1 |= TIM_CR1_CEN;  // Start TIM3
        }
    }
}

void TIM2_IRQHandler(void)
{
    if (TIM2->SR & TIM_SR_UIF)
    {
        TIM2->SR &= ~TIM_SR_UIF; // Clear interrupt flag
        seconds++;
        if (seconds >= 60)
        {
            seconds = 0;
            minutes++;
        }
    }
}

void TIM3_IRQHandler(void)
{
    if (TIM3->SR & TIM_SR_UIF)
    {
        TIM3->SR &= ~TIM_SR_UIF; // Clear interrupt flag
        count++;
        if (count > 99)
        {
            count = 0;
        }
    }
}
