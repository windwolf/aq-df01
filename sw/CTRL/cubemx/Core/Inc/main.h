/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"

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
#define GPI_MT_COIN_Pin GPIO_PIN_5
#define GPI_MT_COIN_GPIO_Port GPIOA
#define GPI_MT_ALM_Pin GPIO_PIN_6
#define GPI_MT_ALM_GPIO_Port GPIOA
#define GPI_MT_RES_Pin GPIO_PIN_7
#define GPI_MT_RES_GPIO_Port GPIOA
#define ADC1_IN12_OILPRES_Pin GPIO_PIN_1
#define ADC1_IN12_OILPRES_GPIO_Port GPIOB
#define GPO_MT_DIR_Pin GPIO_PIN_6
#define GPO_MT_DIR_GPIO_Port GPIOC
#define GPI_CLRBT_Pin GPIO_PIN_10
#define GPI_CLRBT_GPIO_Port GPIOC
#define GPO_BT_ATEN_Pin GPIO_PIN_4
#define GPO_BT_ATEN_GPIO_Port GPIOB
#define GPI_BT_STA_Pin GPIO_PIN_5
#define GPI_BT_STA_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
