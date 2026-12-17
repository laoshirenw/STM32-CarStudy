#pragma once
#include <stdint.h>
typedef struct { int gState; } UART_HandleTypeDef;
typedef struct { int dummy; } TIM_HandleTypeDef;
extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim3;
enum {HAL_OK, HAL_UART_STATE_READY=0, GPIO_PIN_RESET=0, GPIO_PIN_SET, LED_GPIO_Port, LED_Pin};
uint32_t HAL_GetTick(void);
int HAL_UART_Receive_IT(UART_HandleTypeDef *, uint8_t *, uint16_t);
int HAL_UART_Transmit_IT(UART_HandleTypeDef *, uint8_t *, uint16_t);
void HAL_UART_AbortReceive(UART_HandleTypeDef *);
void Error_Handler(void);
#define __get_PRIMASK() 0u
#define __disable_irq() ((void)0)
#define __set_PRIMASK(mask) ((void)(mask))
#define HAL_GPIO_WritePin(a,b,c) ((void)0)
#define HAL_GPIO_TogglePin(a,b) ((void)0)
#define __HAL_TIM_SET_COMPARE(a,b,c) ((void)0)
