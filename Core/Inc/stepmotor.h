#ifndef __STEPMOTOR_H
#define __STEPMOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f1xx_hal.h"

/* Exported constants --------------------------------------------------------*/
// 步进电机 GPIO 定义
#define MOTOR_A_GPIO_PIN     GPIO_PIN_4
#define MOTOR_B_GPIO_PIN     GPIO_PIN_5
#define MOTOR_C_GPIO_PIN     GPIO_PIN_6
#define MOTOR_D_GPIO_PIN     GPIO_PIN_7
#define MOTOR_GPIO_PORT      GPIOA
#define MOTOR_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()

// 步进电机控制宏
#define MOTOR_A_LOW()       HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_A_GPIO_PIN, GPIO_PIN_RESET)
#define MOTOR_A_HIGH()      HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_A_GPIO_PIN, GPIO_PIN_SET)
#define MOTOR_B_LOW()       HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_B_GPIO_PIN, GPIO_PIN_RESET)
#define MOTOR_B_HIGH()      HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_B_GPIO_PIN, GPIO_PIN_SET)
#define MOTOR_C_LOW()       HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_C_GPIO_PIN, GPIO_PIN_RESET)
#define MOTOR_C_HIGH()      HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_C_GPIO_PIN, GPIO_PIN_SET)
#define MOTOR_D_LOW()       HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_D_GPIO_PIN, GPIO_PIN_RESET)
#define MOTOR_D_HIGH()      HAL_GPIO_WritePin(MOTOR_GPIO_PORT, MOTOR_D_GPIO_PIN, GPIO_PIN_SET)

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
void MOTOR_Init(void);
void MOTOR_Direction_Angle(uint8_t dir, uint8_t num, uint16_t angle, uint8_t dly);
void MOTOR_STOP(void);

#ifdef __cplusplus
}
#endif

#endif /* __STEPMOTOR_H */
