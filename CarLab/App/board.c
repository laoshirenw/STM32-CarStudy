#include "board.h"

void Board_Start(void)
{
    if (LAB >= 6 && HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
    if (LAB >= 7 && HAL_TIM_Base_Start(&htim4) != HAL_OK) Error_Handler();
    if (LAB >= 4) {
        Motor((Wheels){0,0});
        if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
        if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK) Error_Handler();
    }
}

static int Limit(int v)
{
    if (v > 7200) return 7200;
    if (v < -7200) return -7200;
    return v;
}

void Motor(Wheels v)
{
    int l = Limit(v.left), r = Limit(v.right);
    HAL_GPIO_WritePin(GPIOB, AIN1_Pin, l > 0 ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, AIN2_Pin, l < 0 ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, BIN1_Pin, r < 0 ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, BIN2_Pin, r > 0 ? GPIO_PIN_RESET : GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, l < 0 ? -l : l);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, r < 0 ? -r : r);
}

void Servo(int angle)
{
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, Pulse(angle));
}

uint8_t Sensors(void)
{
    uint8_t x2 = HAL_GPIO_ReadPin(GPIOB, X2_Pin);
    uint8_t x1 = HAL_GPIO_ReadPin(GPIOB, X1_Pin);
    uint8_t x3 = HAL_GPIO_ReadPin(GPIOB, X3_Pin);
    uint8_t x4 = HAL_GPIO_ReadPin(GPIOB, X4_Pin);
    return ((x2 << 3) | (x1 << 2) | (x3 << 1) | x4) ^ LINE_XOR;
}

void DelayUs(uint16_t us)
{
    uint16_t start = __HAL_TIM_GET_COUNTER(&htim4);
    while (WidthUs(start, __HAL_TIM_GET_COUNTER(&htim4)) < us) {}
}

enum { IDLE, RISE, FALL, DONE };
static volatile uint8_t echo;
static volatile uint16_t t0, width;
static uint32_t fired;

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin != ECHO_Pin || (echo != RISE && echo != FALL)) return;
    uint16_t t = __HAL_TIM_GET_COUNTER(&htim4);
    if (HAL_GPIO_ReadPin(ECHO_GPIO_Port, ECHO_Pin) == GPIO_PIN_SET) {
        if (echo == RISE) {
            t0 = t;
            echo = FALL;
        }
    } else if (echo == FALL) {
        width = WidthUs(t0, t);
        echo = DONE;
    }
}

void Echo_Cancel(void)
{
    echo = IDLE;
}

int Range_Step(uint32_t now, int *cm)
{
    if (echo == DONE) {
        *cm = DistanceCm(width);
        echo = IDLE;
        return 1;
    }
    if (echo != IDLE && now - fired >= 30) {
        echo = IDLE;
        *cm = -1;
        return 1;
    }
    if (echo == IDLE && now - fired >= 80) {
        fired = now;
        echo = RISE;
        HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, GPIO_PIN_SET);
        DelayUs(12);
        HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, GPIO_PIN_RESET);
    }
    return 0;
}
