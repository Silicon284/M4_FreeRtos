
#include <string.h>  // For memset
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include "stm32h7xx_hal.h"
#include "stm32h7xx_nucleo.h"
#include <stdio.h>
#include "Bluetooth_Console.h"
#include "FreeRTOS.h"
#include "FreeRTOS_task.h"
#include "queue.h"

#define MT_ENABLE 1

// Motor A Enable Pin
#define MT_A_EN_PIN                                GPIO_PIN_6
#define MT_A_GPIO_PORT                              GPIOC
#define MT_A_EN_GPIO_CLK_ENABLE()                  __HAL_RCC_GPIOB_CLK_ENABLE()
#define MT_A_EN_GPIO_CLK_DISABLE()                 __HAL_RCC_GPIOB_CLK_DISABLE()

// Motor A Direction Control Pins
#define MT_A_IN1_PIN                               GPIO_PIN_7
#define MT_A_IN1_GPIO_PORT                         GPIOC
#define MT_A_IN1_GPIO_CLK_ENABLE()                 __HAL_RCC_GPIOB_CLK_ENABLE()
#define MT_A_IN1_GPIO_CLK_DISABLE()                __HAL_RCC_GPIOB_CLK_DISABLE()
#define MT_A_IN1_AF                                GPIO_AF2_TIM12  // GPIO function

#define MT_A_IN2_PIN                               GPIO_PIN_5
#define MT_A_IN2_GPIO_PORT                         GPIOC
#define MT_A_IN2_GPIO_CLK_ENABLE()                 __HAL_RCC_GPIOC_CLK_ENABLE()
#define MT_A_IN2_GPIO_CLK_DISABLE()                __HAL_RCC_GPIOC_CLK_DISABLE()

// Motor A Current Sense Pin (now using ADC3)
#define MT_A_SENSE_PIN                             GPIO_PIN_1  // PC1 = ADC123_CH11
#define MT_A_SENSE_GPIO_PORT                       GPIOC
#define MT_A_SENSE_GPIO_CLK_ENABLE()               __HAL_RCC_GPIOC_CLK_ENABLE()
#define MT_A_SENSE_GPIO_CLK_DISABLE()              __HAL_RCC_GPIOC_CLK_DISABLE()

// Motor B Enable Pin
#define MT_B_EN_PIN                                GPIO_PIN_2
#define MT_B_EN_GPIO_PORT                          GPIOC
#define MT_B_EN_GPIO_CLK_ENABLE()                  __HAL_RCC_GPIOC_CLK_ENABLE()
#define MT_B_EN_GPIO_CLK_DISABLE()                 __HAL_RCC_GPIOC_CLK_DISABLE()
#define MT_B_EN_AF                                 GPIO_AF1_TIM2  // For PWM

// Motor B Direction Control Pins
#define MT_B_IN1_PIN                               GPIO_PIN_3
#define MT_B_IN1_GPIO_PORT                         GPIOC
#define MT_B_IN1_GPIO_CLK_ENABLE()                 __HAL_RCC_GPIOC_CLK_ENABLE()
#define MT_B_IN1_GPIO_CLK_DISABLE()                __HAL_RCC_GPIOC_CLK_DISABLE()
#define MT_B_IN1_AF                                GPIO_AF0_SWJ  // GPIO function

#define MT_B_IN2_PIN                               GPIO_PIN_4
#define MT_B_IN2_GPIO_PORT                         GPIOC
#define MT_B_IN2_GPIO_CLK_ENABLE()                 __HAL_RCC_GPIOC_CLK_ENABLE()
#define MT_B_IN2_GPIO_CLK_DISABLE()                __HAL_RCC_GPIOC_CLK_DISABLE()
#define MT_B_IN2_AF                                GPIO_AF0_SWJ  // GPIO function

// Motor B Current Sense Pin (using ADC3)
#define MT_B_SENSE_PIN                             GPIO_PIN_0  // PC0 = ADC123_CH10  
#define MT_B_SENSE_GPIO_PORT                       GPIOC
#define MT_B_SENSE_GPIO_CLK_ENABLE()               __HAL_RCC_GPIOC_CLK_ENABLE()
#define MT_B_SENSE_GPIO_CLK_DISABLE()              __HAL_RCC_GPIOC_CLK_DISABLE()

GPIO_InitTypeDef Motor_gpio_structure;

// ADC handle for motor current sensing using ADC3
ADC_HandleTypeDef hadc3;
ADC_ChannelConfTypeDef sConfig = {0};
ADC_MultiModeTypeDef multimode = {0};
extern QueueHandle_t xUartQueue;
/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void MT_Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {    
    Terminal_Display("Hello from Error Handler\r\n");
    //HAL_Delay(10000); // Delay to avoid flooding the UART
  }
  /* USER CODE END Error_Handler_Debug */
}
void MotorControl_Init(void)
{
    // Enable all required GPIO clocks
    MT_A_EN_GPIO_CLK_ENABLE();
    MT_A_IN1_GPIO_CLK_ENABLE();
    MT_A_IN2_GPIO_CLK_ENABLE();
    MT_A_SENSE_GPIO_CLK_ENABLE();
    MT_B_EN_GPIO_CLK_ENABLE();
    MT_B_IN1_GPIO_CLK_ENABLE();
    MT_B_IN2_GPIO_CLK_ENABLE();
    MT_B_SENSE_GPIO_CLK_ENABLE();
    
    // Initialize Motor A Enable Pin (PWM)
    Motor_gpio_structure.Pin = MT_A_EN_PIN;
    Motor_gpio_structure.Mode = GPIO_MODE_AF_PP;
    Motor_gpio_structure.Speed = GPIO_SPEED_FREQ_HIGH;
    Motor_gpio_structure.Pull = GPIO_NOPULL;
    //Motor_gpio_structure.Alternate = MT_A_EN_AF;
    HAL_GPIO_Init(MT_A_GPIO_PORT, &Motor_gpio_structure);
    
    // Initialize Motor A Direction Control Pin 1
    Motor_gpio_structure.Pin = MT_A_IN1_PIN;
    Motor_gpio_structure.Mode = GPIO_MODE_OUTPUT_PP;
    Motor_gpio_structure.Speed = GPIO_SPEED_FREQ_HIGH;
    Motor_gpio_structure.Pull = GPIO_NOPULL;
    Motor_gpio_structure.Alternate = MT_A_IN1_AF;
    HAL_GPIO_Init(MT_A_IN1_GPIO_PORT, &Motor_gpio_structure);
    
    // Initialize Motor A Direction Control Pin 2
    Motor_gpio_structure.Pin = MT_A_IN2_PIN;
    Motor_gpio_structure.Mode = GPIO_MODE_OUTPUT_PP;
    Motor_gpio_structure.Speed = GPIO_SPEED_FREQ_HIGH;
    Motor_gpio_structure.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(MT_A_IN2_GPIO_PORT, &Motor_gpio_structure);
    
    // Initialize Motor A Current Sense Pin (ADC)
    Motor_gpio_structure.Pin = MT_A_SENSE_PIN;
    Motor_gpio_structure.Mode = GPIO_MODE_ANALOG;
    Motor_gpio_structure.Speed = GPIO_SPEED_FREQ_LOW;
    Motor_gpio_structure.Pull = GPIO_NOPULL;
    // No alternate function for analog pins
    HAL_GPIO_Init(MT_A_SENSE_GPIO_PORT, &Motor_gpio_structure);
    
    // Initialize Motor B Enable Pin (PWM)
    Motor_gpio_structure.Pin = MT_B_EN_PIN;
    Motor_gpio_structure.Mode = GPIO_MODE_AF_PP;
    Motor_gpio_structure.Speed = GPIO_SPEED_FREQ_HIGH;
    Motor_gpio_structure.Pull = GPIO_NOPULL;
    Motor_gpio_structure.Alternate = MT_B_EN_AF;
    HAL_GPIO_Init(MT_B_EN_GPIO_PORT, &Motor_gpio_structure);
    
    // Initialize Motor B Direction Control Pin 1
    Motor_gpio_structure.Pin = MT_B_IN1_PIN;
    Motor_gpio_structure.Mode = GPIO_MODE_OUTPUT_PP;
    Motor_gpio_structure.Speed = GPIO_SPEED_FREQ_HIGH;
    Motor_gpio_structure.Pull = GPIO_NOPULL;
    Motor_gpio_structure.Alternate = MT_B_IN1_AF;
    HAL_GPIO_Init(MT_B_IN1_GPIO_PORT, &Motor_gpio_structure);
    
    // Initialize Motor B Direction Control Pin 2
    Motor_gpio_structure.Pin = MT_B_IN2_PIN;
    Motor_gpio_structure.Mode = GPIO_MODE_OUTPUT_PP;
    Motor_gpio_structure.Speed = GPIO_SPEED_FREQ_HIGH;
    Motor_gpio_structure.Pull = GPIO_NOPULL;
    Motor_gpio_structure.Alternate = MT_B_IN2_AF;
    HAL_GPIO_Init(MT_B_IN2_GPIO_PORT, &Motor_gpio_structure);
    
    // Initialize Motor B Current Sense Pin (ADC)
    Motor_gpio_structure.Pin = MT_B_SENSE_PIN;
    Motor_gpio_structure.Mode = GPIO_MODE_ANALOG;
    Motor_gpio_structure.Speed = GPIO_SPEED_FREQ_LOW;
    Motor_gpio_structure.Pull = GPIO_NOPULL;
    // No alternate function for analog pins
    HAL_GPIO_Init(MT_B_SENSE_GPIO_PORT, &Motor_gpio_structure);
    
    // Set initial states - Motors disabled
    HAL_GPIO_WritePin(MT_A_IN1_GPIO_PORT, MT_A_IN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MT_A_IN2_GPIO_PORT, MT_A_IN2_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MT_B_IN1_GPIO_PORT, MT_B_IN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MT_B_IN2_GPIO_PORT, MT_B_IN2_PIN, GPIO_PIN_RESET);
}

void MotorControl_ADC_Reset(void)
{
    Terminal_Display("MotorControl_ADC_Reset: Starting ADC3 hardware reset...\r\n");

    // Force ADC3 reset
    __HAL_RCC_ADC3_FORCE_RESET();
    HAL_Delay(5);
    __HAL_RCC_ADC3_RELEASE_RESET();
    HAL_Delay(5);
    
    // Clear any previous state
    memset(&hadc3, 0, sizeof(hadc3));

    char reset_complete[] = "MotorControl_ADC_Reset: ADC3 hardware reset complete\r\n";
    Terminal_Display(reset_complete);
}

void MotorControl_ADC_Channel_Init(void){
    UartMessage_t msg;
    // Configure ADC3 Channel 11 for PC1 (Motor A Current Sense)
    sConfig.Channel                 = ADC_CHANNEL_TEMPSENSOR;  // PC1 is ADC3 Channel 11 /*TEMP SENSOR PIN is NOT MAPPED TO EXTERNAL PORT GPIOs*/
    sConfig.Rank                    = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime            = ADC_SAMPLETIME_2CYCLES_5;  // Longer sampling for stability
    sConfig.SingleDiff              = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber            = ADC_OFFSET_NONE;
    sConfig.Offset                  = 0;
    sConfig.OffsetSignedSaturation  = DISABLE;

    HAL_StatusTypeDef adc3_ch_status = HAL_ADC_ConfigChannel(&hadc3, &sConfig);
    if (adc3_ch_status != HAL_OK)
    {
        snprintf(msg.text, MSG_LEN, "ADC3 Ch Error: %d, State: 0x%lX\r\n", adc3_ch_status, (unsigned long)hadc3.State);
        Terminal_Display(msg.text);
        MT_Error_Handler();
    }
    
    //HAL_Delay(50);  // Initial delay for regulator
}

void MotorControl_ADC_Init(void)
{
    UartMessage_t msg;
    // Perform complete ADC3 reset first
    //MotorControl_ADC_Reset();

    __HAL_RCC_ADC3_CLK_ENABLE();
    //HAL_Delay(10);  // Allow clock to stabilize
    
    // Configure ADC3 for PC1 (MT_A_SENSE) - Channel 11
    hadc3.Instance                      = ADC3;
    hadc3.Init.ClockPrescaler           = ADC_CLOCK_ASYNC_DIV8;  // Slower clock for stability
    hadc3.Init.Resolution               = ADC_RESOLUTION_12B;
    hadc3.Init.ScanConvMode             = ADC_SCAN_DISABLE;
    hadc3.Init.EOCSelection             = ADC_EOC_SINGLE_CONV;
    hadc3.Init.LowPowerAutoWait         = DISABLE;
    hadc3.Init.ContinuousConvMode       = DISABLE;
    hadc3.Init.NbrOfConversion          = 1;
    hadc3.Init.DiscontinuousConvMode    = DISABLE;
    hadc3.Init.ExternalTrigConv         = ADC_SOFTWARE_START;
    hadc3.Init.ExternalTrigConvEdge     = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc3.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;
    hadc3.Init.Overrun                  = ADC_OVR_DATA_OVERWRITTEN;
    hadc3.Init.LeftBitShift             = ADC_LEFTBITSHIFT_NONE;
    hadc3.Init.OversamplingMode         = DISABLE;

    HAL_StatusTypeDef adc3_status = HAL_ADC_Init(&hadc3);
    if (adc3_status != HAL_OK)
    {
        sprintf(msg.text, "ADC3 Init Error: %d, State: 0x%lX\r\n", adc3_status, (unsigned long)hadc3.State);
        Terminal_Display(msg.text);
        MT_Error_Handler();
    }

    // multimode.Mode = ADC_MODE_INDEPENDENT;
    // if (HAL_ADCEx_MultiModeConfigChannel(&hadc3, &multimode) != HAL_OK)
    // {
    //     Error_Handler();
    // }

    // // Calibrate ADC3 for better accuracy
    // HAL_StatusTypeDef cal_status = HAL_ADCEx_Calibration_Start(&hadc3, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
    
    MotorControl_ADC_Channel_Init();

    sprintf(msg.text, "ADC3- State: 0x%lx , ready for conversions!\r\n", (unsigned long)hadc3.State);
    Terminal_Display(msg.text);
}

uint16_t MotorControl_ReadCurrentA(void)
{
    uint16_t adcValue = 0;
    static uint8_t error_count = 0;
    UartMessage_t msg;

    /* Check if ADC is in error state and try to recover*/
    if (hadc3.State & HAL_ADC_STATE_ERROR_INTERNAL) {
        error_count++;
    }
    
    /*Ensure ADC is ready before starting*/
    if (hadc3.State != HAL_ADC_STATE_READY) {
        HAL_ADC_Stop(&hadc3);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    
    /* Start ADC conversion*/
    HAL_StatusTypeDef start_status = HAL_ADC_Start(&hadc3);
    vTaskDelay(pdMS_TO_TICKS(500));  /* Longer delay for stability*/
    
    if (start_status == HAL_OK)
    {
        /* Wait for conversion to complete with timeout*/
        HAL_StatusTypeDef poll_status = HAL_ADC_PollForConversion(&hadc3, 1000);

        if (poll_status == HAL_OK) {
            /* Get the converted value*/
            adcValue = HAL_ADC_GetValue(&hadc3);
            error_count = 0;  /* Reset error count on successful read*/
                        
            sprintf(msg.text, "ReadCurrentA: %d\r\n", adcValue);
            if (xQueueSend(xUartQueue, &msg, pdMS_TO_TICKS(100)) != pdPASS) 
            {
                /* Queue full, message not sent */
            }
        }
        else {
            error_count++;
            snprintf(msg.text, MSG_LEN, "ReadCurrentA: failed, status = %d, errors = %d\r\n", poll_status, error_count);
            if (xQueueSend(xUartQueue, &msg, pdMS_TO_TICKS(100)) != pdPASS) 
            {
                /* Queue full, message not sent */
            }
        }
        HAL_ADC_Stop(&hadc3);
    }
    else {
        error_count++;
        snprintf(msg.text, MSG_LEN, "ReadCurrentA: failed, status = %d, state = 0x%lX, errors = %d\r\n", 
                start_status, (unsigned long)hadc3.State, error_count);
        if (xQueueSend(xUartQueue, &msg, pdMS_TO_TICKS(100)) != pdPASS) 
        {
            /* Queue full, message not sent */
        }

         /* Try simple reset if ADC3 is stuck*/
        if (hadc3.State != HAL_ADC_STATE_READY) {
            HAL_ADC_Stop(&hadc3);
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }
}

void MotorControl_SetMotorA_Direction(uint8_t direction)
{
    if (direction == 0) {
        HAL_GPIO_WritePin(MT_A_IN1_GPIO_PORT, MT_A_IN1_PIN, GPIO_PIN_SET);
        HAL_GPIO_WritePin(MT_A_IN2_GPIO_PORT, MT_A_IN2_PIN, GPIO_PIN_RESET);
    } else if(direction == 1) {
        HAL_GPIO_WritePin(MT_A_IN1_GPIO_PORT, MT_A_IN1_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MT_A_IN2_GPIO_PORT, MT_A_IN2_PIN, GPIO_PIN_SET);
    }
    else {
        // Invalid direction, stop the motor
        HAL_GPIO_WritePin(MT_A_IN1_GPIO_PORT, MT_A_IN1_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MT_A_IN2_GPIO_PORT, MT_A_IN2_PIN, GPIO_PIN_RESET);
    }
}

void MotorControl_SetMotorB_Direction(uint8_t direction)
{
    if (direction == 0) {
        HAL_GPIO_WritePin(MT_B_IN1_GPIO_PORT, MT_B_IN1_PIN, GPIO_PIN_SET);
        HAL_GPIO_WritePin(MT_B_IN2_GPIO_PORT, MT_B_IN2_PIN, GPIO_PIN_RESET);
    } else if(direction == 1) {
        HAL_GPIO_WritePin(MT_B_IN1_GPIO_PORT, MT_B_IN1_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MT_B_IN2_GPIO_PORT, MT_B_IN2_PIN, GPIO_PIN_SET);
    }
    else {
        // Invalid direction, stop the motor
        HAL_GPIO_WritePin(MT_B_IN1_GPIO_PORT, MT_B_IN1_PIN, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(MT_B_IN2_GPIO_PORT, MT_B_IN2_PIN, GPIO_PIN_RESET);
    }
}