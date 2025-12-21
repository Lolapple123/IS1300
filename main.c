/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include <stdint.h>
#include <stdbool.h>
#include "stm32l4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* Shift register pins */


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    VERT_GREEN,
    VERT_ORANGE,
    HORZ_GREEN,
    HORZ_ORANGE
} TrafficState;

typedef enum {
    AXIS_VERTICAL,
    AXIS_HORIZONTAL
} Axis;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
//använde testen för att se var alla lampor låg
#define LED_CAR1_RED     0x000001
#define LED_CAR1_YELLOW  0x000002
#define LED_CAR1_GREEN   0x000004
#define LED_PED1_RED     0x000008
#define LED_PED1_GREEN   0x000010
#define LED_PED1_BLUE    0x000020


#define LED_CAR2_RED     0x000100
#define LED_CAR2_YELLOW  0x000200
#define LED_CAR2_GREEN   0x000400
#define LED_PED2_RED     0x000800
#define LED_PED2_GREEN   0x001000
#define LED_PED2_BLUE    0x002000


#define LED_CAR3_RED     0x010000
#define LED_CAR3_YELLOW  0x020000
#define LED_CAR3_GREEN   0x040000
#define LED_CAR4_RED     0x080000
#define LED_CAR4_YELLOW  0x100000
#define LED_CAR4_GREEN   0x200000

#define toggleFreq      250     // R1.2: toggle indicator frequency while waiting
#define pedestrianDelay  500     // R1.3: delay before cars turn red after button pressed
#define walkingDelay    3000     // R1.4: pedestrian green duration
#define orangeDelay     1000     // R1.6: car orange (yellow) duration
#define greenDelay		2000
#define redDelayMax		5000


#define PED2_CAR_MOVING (LED_CAR2_GREEN | LED_CAR2_YELLOW)
#define PED2_INDICATOR  LED_PED2_BLUE   //för att senare ändra för task 2
//För task 1. Ser till att båda sidor är röda eller oranga/gula och de är motsatta så det borde vara samma sak

//för task 2
#define VERTICAL_GREEN   (LED_CAR1_GREEN | LED_CAR3_GREEN)
#define VERTICAL_RED     (LED_CAR1_RED   | LED_CAR3_RED)
#define VERTICAL_YELLOW  (LED_CAR1_YELLOW | LED_CAR3_YELLOW)
#define HORIZONTAL_YELLOW  (LED_CAR2_YELLOW | LED_CAR4_YELLOW)

#define HORIZONTAL_GREEN (LED_CAR2_GREEN | LED_CAR4_GREEN)
#define HORIZONTAL_RED   (LED_CAR2_RED   | LED_CAR4_RED)

//gör livet lättare
#define CAR1_ACTIVE  (HAL_GPIO_ReadPin(CAR_SW1_GPIO_Port, CAR_SW1_Pin) == GPIO_PIN_RESET)
#define CAR2_ACTIVE  (HAL_GPIO_ReadPin(CAR_SW2_GPIO_Port, CAR_SW2_Pin) == GPIO_PIN_RESET)
#define CAR3_ACTIVE  (HAL_GPIO_ReadPin(CAR_SW3_GPIO_Port, CAR_SW3_Pin) == GPIO_PIN_RESET)
#define CAR4_ACTIVE  (HAL_GPIO_ReadPin(CAR_SW4_GPIO_Port, CAR_SW4_Pin) == GPIO_PIN_RESET)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
uint32_t ledstate = 0;
bool pedRequest = false;       //När man trycker knappen ska det bli true och då går den i "blinka" läge
bool pedestrianGreen = false;
uint32_t pedPressTime = 0;
uint32_t lastToggleTime = 0;
uint32_t pedStartTime = 0;


//Task 2
static TrafficState state = VERT_GREEN;
static uint32_t stateStartTime = 0;
static uint32_t lastCarOnRedTime = 0; // for redDelayMax
static Axis currentAxis = AXIS_VERTICAL;
static bool inTransition = false;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
void Task1_Pedestrian(void);
void Task2_Cars(void);
void TrafficLightTest(void);
void SR_WriteWord(uint16_t data);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void SR_Write24Bits(uint32_t data)
{
    // data is 24 bits: MSB first
    for(int i = 23; i >= 0; i--)
    {
        HAL_GPIO_WritePin(SR_DATA_GPIO_Port, SR_DATA_Pin, (data & (1 << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(SR_CLOCK_GPIO_Port, SR_CLOCK_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(SR_CLOCK_GPIO_Port, SR_CLOCK_Pin, GPIO_PIN_RESET);
    }

    // Latch the data to output
    HAL_GPIO_WritePin(SR_LATCH_GPIO_Port, SR_LATCH_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(SR_LATCH_GPIO_Port, SR_LATCH_Pin, GPIO_PIN_RESET);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */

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
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_GPIO_WritePin(SR_RST_GPIO_Port, SR_RST_Pin, GPIO_PIN_RESET);
  HAL_Delay(1);  // hold low briefly
  HAL_GPIO_WritePin(SR_RST_GPIO_Port, SR_RST_Pin, GPIO_PIN_SET);

  // Enable outputs
  HAL_GPIO_WritePin(SR_OE_GPIO_Port, SR_OE_Pin, GPIO_PIN_RESET); // active low
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  //ledstate = LED_CAR2_GREEN | LED_CAR4_GREEN | LED_PED2_RED | LED_CAR1_RED | LED_CAR3_RED; //bara en kopia så att det är lätt att ha reda på
  //ledstate = LED_CAR2_GREEN | LED_CAR4_GREEN | LED_CAR1_RED | LED_CAR3_RED;
  ledstate = LED_CAR1_GREEN | LED_CAR3_GREEN | LED_CAR2_RED | LED_CAR4_RED;
  state = VERT_GREEN;
  stateStartTime = HAL_GetTick();
  SR_Write24Bits(ledstate);
  while (1)
  {
	  //Task1_Pedestrian();
	  Task2_Cars();
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LD2_Pin|SR_RST_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, SR_LATCH_Pin|SR_DATA_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, SR_OE_Pin|SR_CLOCK_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD2_Pin SR_RST_Pin */
  GPIO_InitStruct.Pin = LD2_Pin|SR_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : CAR_SW1_Pin */
  GPIO_InitStruct.Pin = CAR_SW1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(CAR_SW1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : SR_LATCH_Pin SR_DATA_Pin */
  GPIO_InitStruct.Pin = SR_LATCH_Pin|SR_DATA_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : CAR_SW2_Pin CAR_SW3_Pin PED_SW2_Pin */
  GPIO_InitStruct.Pin = CAR_SW2_Pin|CAR_SW3_Pin|PED_SW2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : SR_OE_Pin SR_CLOCK_Pin */
  GPIO_InitStruct.Pin = SR_OE_Pin|SR_CLOCK_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : CAR_SW4_Pin PED_SW1_Pin */
  GPIO_InitStruct.Pin = CAR_SW4_Pin|PED_SW1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}



/* USER CODE BEGIN 4 */
void Task1_Pedestrian(void)
{
	uint32_t now = HAL_GetTick();

	// Check if button pressed
	if (!pedestrianGreen && HAL_GPIO_ReadPin(PED_SW2_GPIO_Port, PED_SW2_Pin) == GPIO_PIN_RESET)
	{
	    pedRequest = true;
	    pedPressTime = now; // record time of button press
	}

	// Toggle indicator if requested and pedestrian not yet green
	if (pedRequest && !pedestrianGreen)
	{
	    if (now - lastToggleTime >= toggleFreq)
	    {
	        lastToggleTime = now;
	        ledstate ^= PED2_INDICATOR;  // toggle indicator
	        SR_Write24Bits(ledstate);
	    }
	}

	// Check if pedestrian crossing should turn green
	if (pedRequest && (now - pedPressTime >= pedestrianDelay))
	{
	    // Stop cars
		// Green → Orange → Red
		ledstate &= ~(LED_CAR2_GREEN | LED_CAR4_GREEN); // turn off green
		ledstate |= (LED_CAR2_YELLOW | LED_CAR4_YELLOW); // turn on orange
		SR_Write24Bits(ledstate);
		HAL_Delay(orangeDelay);

		// Orange → Red
		ledstate &= ~(LED_CAR2_YELLOW | LED_CAR4_YELLOW); // turn off orange
		ledstate |= (LED_CAR2_RED | LED_CAR4_RED);       // turn on red
		SR_Write24Bits(ledstate);

	    // Turn pedestrian green
	    ledstate &= ~LED_PED2_RED;
	    ledstate |= LED_PED2_GREEN;

	    // Stop indicator
	    ledstate &= ~PED2_INDICATOR;

	    SR_Write24Bits(ledstate);

	    pedStartTime = now;
	    pedestrianGreen = true;
	    pedRequest = false; // reset request
	}

	// Turn pedestrian back to red after walkingDelay
	if (pedestrianGreen && (now - pedStartTime >= walkingDelay))
	{
        ledstate &= ~LED_PED2_GREEN;
        ledstate |= LED_PED2_RED;

        // Red  yellow  Green
        ledstate &= ~(LED_CAR2_RED | LED_CAR4_RED);   // turn off red
        ledstate |= (LED_CAR2_YELLOW | LED_CAR4_YELLOW); // yellow on
        SR_Write24Bits(ledstate);
        HAL_Delay(orangeDelay);

        // Orange  Green
        ledstate &= ~(LED_CAR2_YELLOW | LED_CAR4_YELLOW); // yellow off
        ledstate |= (LED_CAR2_GREEN | LED_CAR4_GREEN);    // green on
        SR_Write24Bits(ledstate);

	    pedestrianGreen = false;
	}
}

void Task2_Cars(void)
{
    uint32_t now = HAL_GetTick();

    bool vertActive = (CAR1_ACTIVE || CAR3_ACTIVE);
    bool horzActive = (CAR2_ACTIVE || CAR4_ACTIVE);

    /* ---------------- INITIALIZATION (R2.8) ---------------- */
    if (stateStartTime == 0) {
        currentAxis = AXIS_VERTICAL;
        stateStartTime = now;

        ledstate = 0;
        ledstate |= (LED_CAR1_GREEN | LED_CAR3_GREEN);
        ledstate |= (LED_CAR2_RED   | LED_CAR4_RED);
        SR_Write24Bits(ledstate);
        return;
    }

    /* ---------------- NORMAL GREEN STATE ---------------- */
    if (!inTransition)
    {
        /* R2.5: Stay green if cars active and none waiting on red */
        if (currentAxis == AXIS_VERTICAL)
        {
            if (vertActive && !horzActive) return;

            /* R2.6 / R2.4 */
            if ((horzActive && (now - stateStartTime >= redDelayMax)) ||
                (!vertActive && !horzActive && (now - stateStartTime >= greenDelay)))
            {
                inTransition = true;
                stateStartTime = now;

                ledstate &= ~(LED_CAR1_GREEN | LED_CAR3_GREEN);
                ledstate |=  (LED_CAR1_YELLOW | LED_CAR3_YELLOW);
                SR_Write24Bits(ledstate);
            }
        }
        else /* HORIZONTAL GREEN */
        {
            if (horzActive && !vertActive) return;

            if ((vertActive && (now - stateStartTime >= redDelayMax)) ||
                (!vertActive && !horzActive && (now - stateStartTime >= greenDelay)))
            {
                inTransition = true;
                stateStartTime = now;

                ledstate &= ~(LED_CAR2_GREEN | LED_CAR4_GREEN);
                ledstate |=  (LED_CAR2_YELLOW | LED_CAR4_YELLOW);
                SR_Write24Bits(ledstate);
            }
        }
    }

    /* ---------------- ORANGE → GREEN TRANSITION (R2.3) ---------------- */
    else
    {
        if (now - stateStartTime >= orangeDelay)
        {
            inTransition = false;
            stateStartTime = now;

            if (currentAxis == AXIS_VERTICAL)
            {
                currentAxis = AXIS_HORIZONTAL;

                ledstate &= ~(LED_CAR1_YELLOW | LED_CAR3_YELLOW);
                ledstate |=  (LED_CAR1_RED | LED_CAR3_RED);
                ledstate &= ~(LED_CAR2_RED | LED_CAR4_RED);
                ledstate |=  (LED_CAR2_GREEN | LED_CAR4_GREEN);
            }
            else
            {
                currentAxis = AXIS_VERTICAL;

                ledstate &= ~(LED_CAR2_YELLOW | LED_CAR4_YELLOW);
                ledstate |=  (LED_CAR2_RED | LED_CAR4_RED);
                ledstate &= ~(LED_CAR1_RED | LED_CAR3_RED);
                ledstate |=  (LED_CAR1_GREEN | LED_CAR3_GREEN);
            }

            SR_Write24Bits(ledstate);
        }
    }
}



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
#ifdef USE_FULL_ASSERT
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
