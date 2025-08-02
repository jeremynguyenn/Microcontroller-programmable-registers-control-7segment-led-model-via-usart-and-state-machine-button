/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
uint8_t led_pos[5]={0x08,0x10,0x20,0x40,0x80};
uint8_t led_num[11]={0xAF,0xA0,0x6E,0xEA,0xE1,0xCB,0xCF,0xA2,0xEF,0xEB,0x40};
uint8_t disp[5];
char state_1 = 0;
char state_2 = 0;
char state_3 = 0;
int count = 0;
int count_2 = 0;
int phut = 0;
int bt0_state = 0; //Button 0 state
int bt5_state = 0; //Button 5 state
int bt6_state = 0; //Button 6 state
int bt7_state = 0; //Button 7 state
unsigned char data165 = 0xFF;
void data_74_decode(unsigned char data);
void clock(void) {
    GPIOB->ODR |= (1 << 3);  // Set PB3
    GPIOB->ODR &= ~(1 << 3); // Reset PB3
}
void read_74HC165_Data(void)
{
	//PE1 is High by default
	GPIOE->ODR &= ~(1<<1);
	GPIOE->ODR |= (1<<1);
	for(int i = 0; i<8; i++)
	{
		if ((GPIOB->IDR & (1<<4))==0)
			data165 &= ~(1<<(7-i));
		else
			data165 |= (1<<(7-i));
		PB3sendPulse();
	}
}
void data_74_decode(unsigned char data)
{
	//SET Data (DS) mode
	for(int i = 0; i<8; i++) //From 0 to 7
	{
		if ((data & (1<<(7-i))) == 0) //Check from 7th to 0th. If it = 0 => DS(PB5) set to low
		{
			GPIOB->ODR &= ~(1<<5); //Low
		}
		else //Check from 7th to 0th. If it = 1 => DS(PB5) set to High
		{
			GPIOB->ODR |= (1<<5);//High
		}
		//Send a Pulse
		clock();
	}
}
void displayLED(uint32_t numbers)
{
	disp[4] = numbers / 10000;
	disp[3] = numbers%10000/1000;
	disp[2] = numbers%1000/100;
	disp[1] = numbers%100/10;
	disp[0] = numbers%10;
	for(int i=0; i<5; i++)
	{
		data_74_decode(led_pos[4-i]);
		data_74_decode(led_num[disp[i]]);
		GPIOE->ODR |= (1<<0);
		GPIOE->ODR &= ~(1<<0);
	}
}
void get_data_165(void) {
	GPIOE->ODR |= (1<<1);
		GPIOE->ODR &= ~(1<<1);
		GPIOE->ODR |= (1<<1);
		for(int i = 0; i<8; i++)
		{
			if ((GPIOB->IDR & (1<<4))==0)
				data165 &= ~(1<<(7-i));
			else
				data165 |= (1<<(7-i));
			clock();
		}
}

void IC_Clock(void){
	GPIOB->ODR |= (1<<3);  //logic 1 at PB3
	GPIOB->ODR &= ~(1<<3); //logic 0 at PB3
}
void IC_Latch(void){
	GPIOE->ODR |=(1<<0);
	GPIOE->ODR &= ~(1<<0);
}
void IC_data(uint8_t data){ // data: 8bit
	for (int i = 7; i >= 0; i--)
  {
		if ((data>>i) & 1)
			GPIOB->ODR |= (1<<5);
		else
			GPIOB->ODR &= ~(1<<5);
		IC_Clock();  //clock
	}
}

void LED_POS(uint8_t index, uint8_t sym){
	IC_data(led_pos[index]);
	IC_data(led_num[sym]);
	IC_Latch();
}

void GPIO_Setup (void) // PB3 clock, PB5 data, PE0 latch, PE2 LOW to enables
{
		RCC->APB2ENR |= (1<<3)|(1<<6); //E
		RCC->APB1ENR |= (1<<0);
		GPIOB->CRL = 0x44242444; //Set PB3 and PB5 as output
		GPIOB->CRH = (9<<8); //output AF mode for PB10
	  //GPIOB->CRL |= (4<<16); //Set PB4 as input
		GPIOB->ODR = 0xFFFF; //Reset all LEDs
		GPIOE->CRL = 0x44442222; //Enable E0->E3 as output
		GPIOE->ODR &= ~(1<<3);
		GPIOE->ODR &= ~(1<<2);
		TIM2->PSC = 59;
		TIM2->ARR = 2999;
		TIM2-> DIER |= (1<<0);
		NVIC->ISER[0] |= (1<<28);
}

void TIM2_IRQHandler (void)
{
	TIM2->SR &= ~(1<<0);
	count++;
	}
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */
  GPIO_Setup();
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  read_74HC165_Data(); //GET DATA IC TO DATA165
	  			//Button 0
	  			if(((data165 & (1<<0))==0) && (bt0_state == 1))
	  			{
	  				bt0_state = 0;
	  				TIM2->CR1 |= (1<<0);
	  				TIM2_IRQHandler();
	  			}
	  			else if (((data165 & (1<<0))!=0) && (bt0_state == 0))
	  			{
	  				bt0_state = 1;
	  			}
	  			//Button 5
	  			if(((data165 & (1<<5))==0) && (bt5_state == 0))
	  			{
	  				bt5_state = 1;
	  				TIM2->CR1 &=  ~(1<<0);
	  			}
	  			else if (((data165 & (1<<5))!=0) && (bt5_state == 1))
	  			{
	  				bt5_state = 0;
	  			}
	  			//Button 6
	  			if(((data165 & (1<<6))==0) && (bt6_state == 0))
	  			{
	  				value += 10;
	  				bt6_state = 1;
	  			}
	  			else if (((data165 & (1<<6))!=0) && (bt6_state == 1))
	  			{
	  				bt6_state = 0;
	  			}
	  			//Button 7
	  			if(((data165 & (1<<7))==0) && (bt7_state == 0))
	  			{
	  				value +=1;
	  				bt7_state = 1;
	  			}
	  			else if (((data165 & (1<<7))!=0) && (bt7_state == 1))
	  			{
	  				bt7_state = 0;
	  			}
	  			displayLED(count);
	    }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
/**
  * @brief System Clock Configuration
  * @retval None
  */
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

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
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
