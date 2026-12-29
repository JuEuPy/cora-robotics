/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define ENC_L_A_Pin GPIO_PIN_0
#define ENC_L_A_GPIO_Port GPIOA
#define ENC_L_B_Pin GPIO_PIN_1
#define ENC_L_B_GPIO_Port GPIOA
#define MOTOR_STBY_Pin GPIO_PIN_4
#define MOTOR_STBY_GPIO_Port GPIOA
#define TOF_REAR_XSHUT_Pin GPIO_PIN_5
#define TOF_REAR_XSHUT_GPIO_Port GPIOA
#define US_ECHO_Pin GPIO_PIN_7
#define US_ECHO_GPIO_Port GPIOA
#define US_ECHO_EXTI_IRQn EXTI9_5_IRQn
#define RESET_BTN_Pin GPIO_PIN_9
#define RESET_BTN_GPIO_Port GPIOA
#define MOTOR_L_PWM_Pin GPIO_PIN_0
#define MOTOR_L_PWM_GPIO_Port GPIOB
#define MOTOR_R_PWM_Pin GPIO_PIN_1
#define MOTOR_R_PWM_GPIO_Port GPIOB
#define US_TRIG_Pin GPIO_PIN_10
#define US_TRIG_GPIO_Port GPIOB
#define MOTOR_L_IN1_Pin GPIO_PIN_12
#define MOTOR_L_IN1_GPIO_Port GPIOB
#define MOTOR_L_IN2_Pin GPIO_PIN_13
#define MOTOR_L_IN2_GPIO_Port GPIOB
#define MOTOR_R_IN1_Pin GPIO_PIN_14
#define MOTOR_R_IN1_GPIO_Port GPIOB
#define MOTOR_R_IN2_Pin GPIO_PIN_15
#define MOTOR_R_IN2_GPIO_Port GPIOB
#define ENC_R_A_Pin GPIO_PIN_6
#define ENC_R_A_GPIO_Port GPIOB
#define ENC_R_B_Pin GPIO_PIN_7
#define ENC_R_B_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
