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
#define FB_BASE_Pin GPIO_PIN_4
#define FB_BASE_GPIO_Port GPIOA
#define FB_SHOULDER_Pin GPIO_PIN_5
#define FB_SHOULDER_GPIO_Port GPIOA
#define FB_ELBOW_Pin GPIO_PIN_6
#define FB_ELBOW_GPIO_Port GPIOA
#define FB_WRIST_Pin GPIO_PIN_7
#define FB_WRIST_GPIO_Port GPIOA
#define FB_ROTATE_Pin GPIO_PIN_0
#define FB_ROTATE_GPIO_Port GPIOB
#define FB_GRIP_Pin GPIO_PIN_1
#define FB_GRIP_GPIO_Port GPIOB
#define US_A_TRIG_Pin GPIO_PIN_10
#define US_A_TRIG_GPIO_Port GPIOB
#define MOTOR_L_DIR_Pin GPIO_PIN_12
#define MOTOR_L_DIR_GPIO_Port GPIOB
#define TOF_RIGHT_XSHUT_Pin GPIO_PIN_13
#define TOF_RIGHT_XSHUT_GPIO_Port GPIOB
#define MOTOR_R_DIR_Pin GPIO_PIN_14
#define MOTOR_R_DIR_GPIO_Port GPIOB
#define US_A_ECHO_Pin GPIO_PIN_15
#define US_A_ECHO_GPIO_Port GPIOB
#define US_A_ECHO_EXTI_IRQn EXTI15_10_IRQn
#define US_B_ECHO_Pin GPIO_PIN_8
#define US_B_ECHO_GPIO_Port GPIOA
#define US_B_ECHO_EXTI_IRQn EXTI9_5_IRQn
#define RESET_BTN_Pin GPIO_PIN_9
#define RESET_BTN_GPIO_Port GPIOA
#define US_B_TRIG_Pin GPIO_PIN_10
#define US_B_TRIG_GPIO_Port GPIOA
#define TOF_FRONT_XSHUT_Pin GPIO_PIN_15
#define TOF_FRONT_XSHUT_GPIO_Port GPIOA
#define TOF_LEFT_XSHUT_Pin GPIO_PIN_3
#define TOF_LEFT_XSHUT_GPIO_Port GPIOB
#define MOTOR_L_PWM_Pin GPIO_PIN_4
#define MOTOR_L_PWM_GPIO_Port GPIOB
#define MOTOR_R_PWM_Pin GPIO_PIN_5
#define MOTOR_R_PWM_GPIO_Port GPIOB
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
