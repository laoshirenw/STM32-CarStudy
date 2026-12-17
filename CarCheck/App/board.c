#include "board.h"

void Board_Start(void)
{
    Motor((Wheels){0,0});
    if (HAL_TIM_Base_Start(&htim4) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK) Error_Handler();
}

static int Limit(int v)
{
    if (v > 7200) return 7200;
    if (v < -7200) return -7200;
    return v;
}

void Motor(Wheels speed)
{
    int left_pwm = Limit(speed.left);
    int right_pwm = Limit(speed.right);

    GPIO_PinState ain1 = GPIO_PIN_SET;
    GPIO_PinState ain2 = GPIO_PIN_SET;
    GPIO_PinState bin1 = GPIO_PIN_SET;
    GPIO_PinState bin2 = GPIO_PIN_SET;

    if (left_pwm > 0) ain1 = GPIO_PIN_RESET;
    if (left_pwm < 0) ain2 = GPIO_PIN_RESET;
    if (right_pwm > 0) bin2 = GPIO_PIN_RESET;
    if (right_pwm < 0) bin1 = GPIO_PIN_RESET;

    HAL_GPIO_WritePin(GPIOB, AIN1_Pin, ain1);
    HAL_GPIO_WritePin(GPIOB, AIN2_Pin, ain2);
    HAL_GPIO_WritePin(GPIOB, BIN1_Pin, bin1);
    HAL_GPIO_WritePin(GPIOB, BIN2_Pin, bin2);

    if (left_pwm < 0) left_pwm = -left_pwm;
    if (right_pwm < 0) right_pwm = -right_pwm;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, left_pwm);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, right_pwm);
}

void Servo(int angle)
{
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, Pulse(angle));
}

uint8_t Sensors(void)
{
    uint8_t pattern = 0;
    if (HAL_GPIO_ReadPin(GPIOB, X2_Pin) == GPIO_PIN_SET) pattern += 8;
    if (HAL_GPIO_ReadPin(GPIOB, X1_Pin) == GPIO_PIN_SET) pattern += 4;
    if (HAL_GPIO_ReadPin(GPIOB, X3_Pin) == GPIO_PIN_SET) pattern += 2;
    if (HAL_GPIO_ReadPin(GPIOB, X4_Pin) == GPIO_PIN_SET) pattern += 1;
    return pattern ^ LINE_XOR;
}

void DelayUs(uint16_t us)
{
    uint16_t start = __HAL_TIM_GET_COUNTER(&htim4);
    while (WidthUs(start, __HAL_TIM_GET_COUNTER(&htim4)) < us) {}
}

enum { IDLE, RISE, FALL, DONE };
enum { ECHO_TIMEOUT_MS = 30, PING_INTERVAL_MS = 80, TRIGGER_US = 12 };

static volatile uint8_t echo;
static volatile uint16_t rise_time, echo_width;
static uint32_t fired_at;

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin != ECHO_Pin) return;
    if (echo != RISE && echo != FALL) return;

    uint16_t counter = __HAL_TIM_GET_COUNTER(&htim4);
    if (HAL_GPIO_ReadPin(ECHO_GPIO_Port, ECHO_Pin) == GPIO_PIN_SET) {
        if (echo == RISE) {
            rise_time = counter;
            echo = FALL;
        }
    } else if (echo == FALL) {
        echo_width = WidthUs(rise_time, counter);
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
        *cm = DistanceCm(echo_width);
        echo = IDLE;
        return 1;
    }
    if (echo != IDLE && now - fired_at >= ECHO_TIMEOUT_MS) {
        echo = IDLE;
        *cm = -1;
        return 1;
    }
    if (echo == IDLE && now - fired_at >= PING_INTERVAL_MS) {
        fired_at = now;
        echo = RISE;
        HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, GPIO_PIN_SET);
        DelayUs(TRIGGER_US);
        HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, GPIO_PIN_RESET);
    }
    return 0;
}
