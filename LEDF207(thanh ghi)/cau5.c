#include "main.h"
#include <stdio.h>

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
void GPIO_init (void);
void IC_clock (void);
void IC_latch (void);
void IC_send_data (uint8_t data);
void IC_show_LED (uint8_t led, uint8_t symbol);
void IC_display_INT (int n);
void IC_get_data (void);
void IC_3LED (uint8_t led1, uint8_t led2, uint8_t led3);
void TIM2_init (void);
void TIM2_IRQHandler(void);
void IC_display_clock (uint32_t count_second);
void UART1_init (void);
void UART1_send_string (char *str);
void UART1_send_char (char c);
void Display_3_LED (uint16_t led1, uint16_t led2, uint16_t led3);

uint16_t num1 = 0, num2 = 0, num3 = 0;
uint8_t input_data = 0xFF;
uint8_t bt0_state =	0, bt5_state = 0, bt6_state = 0, bt7_state = 0;
uint32_t counting_ms = 0, toggle_LED_threshold = 0;
char Tx_buffer[15];

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
	GPIO_init();
	TIM2_init();
	UART1_init();
	
  while (1)
  {
		IC_get_data(); // 0xE1 --> 1110 0000

		if ((input_data & (1<<0)) == 0 && (bt0_state == 0)){ // button 0 -> increase num1
			num1++;
			if(num1>9) num1 = 0;
			bt0_state = 1;
		} else if (((input_data & (1<<0)) != 0) && (bt0_state == 1)){
			bt0_state = 0;
		}
			
		if ((input_data & (1<<5)) == 0 && (bt5_state == 0)){ // button 5 -> increase num2
			num2++;
			if(num2>9) num2 = 0;
			bt5_state = 1;
		} else if (((input_data & (1<<5)) != 0) && (bt5_state == 1)){
			bt5_state = 0;
		}

		if (( input_data & (1<<6)) == 0 && (bt6_state == 0)){ // button 6 -> increase num3
			num3++;
			if(num3>9) num3 = 0;
			bt6_state = 1;
		} else if (((input_data & (1<<6)) != 0) && (bt6_state == 1)){
			bt6_state = 0;
		}
	
		if (( input_data & (1<<7)) == 0 && (bt7_state == 0)){ // button 7 -> send to terminal and change blinking speed
			//counting_ms = 0;
			toggle_LED_threshold = num1*100 + num2*10 + num3;
			sprintf(Tx_buffer, "%d ms\n", num1*100 + num2*10 + num3);
			UART1_send_string(Tx_buffer);
			bt7_state = 1;
		} else if (((input_data & (1<<7)) != 0) && (bt7_state == 1)){
			bt7_state = 0;
		}

		Display_3_LED(num1, num2, num3);
  }
}

void Display_3_LED (uint16_t led1, uint16_t led2, uint16_t led3)
{
	uint8_t num[10] = {0xAF, 0xA0, 0x6E, 0xEA, 0xE1, 0xCB, 0xCF, 0xA2, 0xEF, 0xEB};
	
	IC_show_LED(0, num[led1]);
	HAL_Delay(1);
	IC_show_LED(1, 0);
	HAL_Delay(1);
	IC_show_LED(2, num[led2]);
	HAL_Delay(1);
	IC_show_LED(3, 0);
	HAL_Delay(1);
	IC_show_LED(4, num[led3]);
	HAL_Delay(1);
}

void UART1_send_char (char c)
{
	// Load and wait for data to be transmited
	USART1->DR = c; 
	while (!(USART1->SR & (1UL<<6)));
}

void UART1_send_string (char *str)
{
	while(*str){
		UART1_send_char(*str);
		str++;
	}
}

void UART1_init (void)
{
/*
	APB2CLK = 16MHz = 16000000Hz
	Target_Baudrate = 9600Hz
	USART1_prescaler = (APB2CLK * 1000000) / (16 * Target_Baudrate) = 104.16667
	
	Set bit4-15 of USART1_BRR = 104
	Set bit0-3 of USART1_BRR = (0.166667 * 16) = 3
*/
	
	// Enable UART1
	RCC->APB2ENR |= (1<<4);
	// Enable UART1
	USART1->CR1 |= (1UL<<13);  
	// Set message frame
	USART1->CR1 &= ~(1UL<<12); // 1 start bit - 8 data bits - n stop bit
	USART1->CR2 &= ~(3UL<<12); // Set number of Stop bit to 1
	USART1->CR1 &= ~(1UL<<10); // Disable pairity bit
	// Set baudrate
	USART1->BRR = (3<<0) | (104<<4);
	// enable Receive/Transmit mode
	USART1->CR1 |= (1UL<<2) | (1UL<<3); 
}

void TIM2_init (void)
{
	// Enable TIM2
	RCC->APB1ENR |= (1<<0);
	// Set prescaler
	TIM2->PSC = 160-1;
	// Set max value
	TIM2->ARR = 100-1;
	// Reset counter
	TIM2->CNT = 0;
	// Enable interupt
	TIM2->DIER |= (1<<0);
	// Enable globle interupt
	NVIC->ISER[0] |= (1<<28);
	// Enable counter
	TIM2->CR1 |= (1<<0);
}

void TIM2_IRQHandler(void)
{
	// Clear interupt flag
	TIM2->SR &= ~(1<<0);
	// Do something
	counting_ms ++;
	if(counting_ms >= toggle_LED_threshold){
		counting_ms = 0;
		GPIOB->ODR ^= (3<<10);
	}
}

void IC_get_data (void)
{
	// Toggle PE1
	GPIOE->ODR |= (1<<1);
	GPIOE->ODR &= ~(1<<1); 
	GPIOE->ODR |= (1<<1);
	// D7 first
	for(char i = 0 ; i < 8; i++){
		if ((GPIOB->IDR & (1UL<< 4)) == 0) // read PB4
			input_data &= ~(1UL<<(7-i));
		else 
			input_data |= (1<<(7-i));
		IC_clock();
	}
}

void IC_display_INT (int n)
{
	uint8_t num[10] = {0xAF, 0xA0, 0x6E, 0xEA, 0xE1, 0xCB, 0xCF, 0xA2, 0xEF, 0xEB};
	uint8_t comp[5] = {
		(n/10) % 100000 / 10000,
		(n/10) % 10000 / 1000,
		(n/10) % 1000 / 100,
		(n/10) % 100 / 10,
		(n/10) % 10 / 1
	};
	
	IC_show_LED(0, num[comp[0]]);
	HAL_Delay(1);
	IC_show_LED(1, num[comp[1]]);
	HAL_Delay(1);
	IC_show_LED(2, num[comp[2]]);
	HAL_Delay(1);
	IC_show_LED(3, num[comp[3]]);
	HAL_Delay(1);
	IC_show_LED(4, num[comp[4]]);
	HAL_Delay(1);
}

void IC_show_LED (uint8_t index, uint8_t symbol)
{
	// Choose LED to display
	uint8_t led[5] = {0x08, 0x10, 0x20, 0x40, 0x80};
	IC_send_data(led[index]);
	// Show symbol
	IC_send_data(symbol);
}

void IC_send_data (uint8_t data)
{
	for (int i=7; i>=0; i--){
		if((data>>i)&1)
			GPIOB->ODR |= (1UL<<5);
		else
			GPIOB->ODR &= ~(1UL<<5);
		IC_clock();
		IC_latch();
	}
}

void IC_clock (void) // Toggle PB3
{
	GPIOB->ODR |= (1UL<<3);
	GPIOB->ODR &= ~(1UL<<3);
}

void IC_latch (void) // Toggle PE0
{
	GPIOE->ODR |= (1UL<<0);
	GPIOE->ODR &= ~(1UL<<0);
}

void GPIO_init(void) // PB3 clock, PB5 data, PE0 latch, PE2 LOW to enables
{
	// Enable GPIOA, GPIOB, GPIOE;
	RCC->AHB1ENR |= (1<<0)|(1<<1)|(1<<4);
	// Reset reg
//	GPIOE->MODER = 0;
//	GPIOB->MODER = 0;
	// Set PB3, PB5, PB10 and PB11 as general output
	GPIOB->MODER &= ~(3<<6);
	GPIOB->MODER &= ~(3<<10);
	GPIOB->MODER &= ~(3<<20);	// reset 2 chan ve 00. vi mac dinh cua port B la 0x0000 0280
	GPIOB->MODER &= ~(3<<22);
	GPIOB->MODER |= (1<<6) | (1<<10) | (1<<20) | (1<<22); // PB3, PB5, PB10, PB11
	// Set PA9 as alternate function UART1_Tx
	GPIOA->MODER |= (2<<18);
	GPIOA->OTYPER &= ~(1<<9);
	GPIOA->OSPEEDR |= (3<<18);
	GPIOA->AFR[1] |= (7<<4);
	// Set P10 as alternate function UART1_Rx
	GPIOA->MODER |= (2<<20);
	GPIOA->OTYPER &= ~(1<<10);
	GPIOA->OSPEEDR |= (3<<20);
	GPIOA->AFR[1] |= (7<<8);
	// Set PE0, PE1 and PE2 as general output
	GPIOE->MODER |= (1<<0) | (1<<2) | (1<<4);
	// Reset all pin to LOW
	GPIOB->ODR = 0;
	GPIOE->ODR &= ~(1UL<<2); // PE2 Logic 0 (Enable IC)
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
