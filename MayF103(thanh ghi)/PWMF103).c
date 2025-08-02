

#include "main.h"
#include <math.h>
#include <stdint.h>

void SystemClock_Config(void);
static void MX_GPIO_Init(void);

void GPIO_init (void);
void IC_clock (void);
void IC_latch (void);

void IC_send_data (uint8_t data);
void IC_show_LED (uint8_t led, uint8_t symbol);
void IC_display_INT (int n);
void IC_get_data (void);

void TIM2_init (void);
void TIM2_update_PWM(uint16_t value);
void IC_display_clock (uint32_t count_second);

uint8_t input_data = 0xFF;
uint8_t bt0_state =	0, bt5_state = 0, bt6_state = 0, bt7_state = 0;
uint32_t counting_s = 0;
static uint16_t led_value = 0;

int main (void)

{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
	GPIO_init();
	TIM2_init();
//	PWM_init();

   while (1)
  {
    IC_get_data(); // 0xE1 --> 1110 0000

    if ((input_data & (1<<5)) == 0 && (bt5_state == 0)){ // button 5 -> increase value by 9
      if (led_value <= 90) {
        led_value += 9;
      } else {
        led_value = 99;
      }
      bt5_state = 1;
				TIM2_update_PWM(99-led_value); // Update PWM duty cycle
    } else if ((input_data & (1<<5)) != 0 && bt5_state == 1) {
      bt5_state = 0;
    }

    if ((input_data & (1<<7)) == 0 && bt7_state == 0) { // button 6 -> reset value
      led_value = 0;
      bt7_state = 1;
				TIM2_update_PWM(99-led_value); // Reset PWM duty cycle
    } else if ((input_data & (1<<7)) != 0 && bt7_state == 1) {
      bt7_state = 0;
    }
		
		if (led_value > 90) {
        GPIOE->ODR |= (1 << 3); // Set PE3 high
      } else {
        GPIOE->ODR &= ~(1 << 3); // Set PE3 low
			}
			
		if (led_value > 90) {
        GPIOE->ODR |= (1 << 3); // Set PE3 high
      } else {
        GPIOE->ODR &= ~(1 << 3); // Set PE3 low
			}
		
    IC_display_INT(led_value);
    HAL_Delay(1); // Adding delay to debounce button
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

void IC_display_INT(int n)
{
    uint8_t num[10] = {0xAF, 0xA0, 0x6E, 0xEA, 0xE1, 0xCB, 0xCF, 0xA2, 0xEF, 0xEB};
    IC_show_LED(0, 0x00); // Blank
    IC_show_LED(1, 0x00); // Blank
    IC_show_LED(2, 0x00); // Blank
    IC_show_LED(3, num[n / 10]); // Tens
    HAL_Delay(1);
    IC_show_LED(4, num[n % 10]); // Units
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


void TIM2_init (void)																// Tim2 config
{
	RCC->APB1ENR |= (1<<0);					// Enable clock tim2
	AFIO->MAPR |= (0B11<<8);			// Full Remap timer 2 
	RCC->APB2ENR |= (1<<3) | (1<<0);		// CLock GPIOB, AFIO
	GPIOB->CRH |= (0b1001<<8); 			// output PB10 AF
	TIM2->PSC = 1599;
	TIM2->ARR = 99;							// 1ms, CLK = 8MHZ
	TIM2->CCR3 = 0;									// intial duty cycle for CH3 
	TIM2->CCMR2 |= (0x6<<4);													// PWM mode 1 - CH3 - TIM2
//	TIM2->CCMR2 |= (0x6<<12);													// PWM mode 1 - CH4 - TIM2
	TIM2->CCER |= (1<<8) | (1<<12); 									// Enable CH3	, CH4 timer 2
	TIM2->CR1 |= (1<<0);															// Enable counter Tim2
//	TIM2->CR1 |= (1<<0); 					// Enable TIM2
//	TIM2->DIER |= (1<<0); 				// Enable interrupt TIM2
//	NVIC->ISER[0] |= (1<<28); 		// Enable global interrupt TIM2 
}

void TIM2_update_PWM(uint16_t value)
{
  uint16_t pwm_value = (uint16_t)((value / 99.0) * TIM2->ARR); // Convert led_value (0-99) to PWM duty cycle (0-99)
  TIM2->CCR3 = pwm_value; // Update PWM duty cycle
}



void GPIO_init (void) 															// PB3 clock, PB5 data, PE0 latch, PE2 LOW to enables	
{
	// Enable GPIOB
	RCC->APB2ENR |= (1UL<<3) | (1UL<<6);
	// Set PB3 and PB5 as general output
	GPIOB->CRL = 0;
	GPIOB->CRL |= (1UL<<12) | (1UL<<20) | (8<<16);			// PB3, PB5
	// Set PE0 and PE2 as general output
	GPIOE->CRL = 0;
	GPIOE->CRL |= (1UL<<8) | (1UL<<0) | (1<<4) |(1<<12); 
	// Reset all pin to LOW
	GPIOB->ODR = 0;
	GPIOE->ODR |= (1<<0);															// Turn on PE0 
	GPIOE->ODR &= ~(1<<2);														// Turn off PE2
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
