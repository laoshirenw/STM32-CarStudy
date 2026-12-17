#include "board.h"
#include <stdio.h>

static uint8_t rx;
static volatile uint8_t latest, stop_pending, rx_fault;
static volatile uint32_t received;
static uint8_t mode, bits;
static uint32_t changed, led_tick, print_tick, trace_tick;
static Nav nav;
static int cm = -1;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != &huart1) return;
    latest = Command(rx);
    if (latest == 0) stop_pending = 1;
    received = HAL_GetTick();
    if (HAL_UART_Receive_IT(&huart1, &rx, 1) != HAL_OK) rx_fault = 1;
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart1) {
        latest = 0;
        stop_pending = 1;
        rx_fault = 1;
    }
}

static uint8_t ReadCommand(uint32_t *now)
{
    uint32_t saved = __get_PRIMASK();
    __disable_irq();
    *now = HAL_GetTick();
    if (stop_pending || rx_fault || *now - received >= LINK_MS) latest = 0;
    uint8_t cmd = latest;
    stop_pending = 0;
    __set_PRIMASK(saved);
    if (rx_fault) {
        HAL_UART_AbortReceive(&huart1);
        rx_fault = 0;
        if (HAL_UART_Receive_IT(&huart1, &rx, 1) != HAL_OK) rx_fault = 1;
        return 0;
    }
    return cmd;
}

static void Print(uint32_t now)
{
    static char line[72];
    if (now - print_tick < 250 || huart1.gState != HAL_UART_STATE_READY) return;
    print_tick = now;
    int n = snprintf(line, sizeof line, "L%02d RX=%u CM=%d TR=%d%d%d%d ST=%u\r\n",
        LAB,(unsigned)mode,cm,bits>>3,(bits>>2)&1,(bits>>1)&1,bits&1,(unsigned)nav.phase);
    if (n > 0 && n < (int)sizeof line)
        HAL_UART_Transmit_IT(&huart1,(uint8_t *)line,(uint16_t)n);
}

void Lab_Init(void)
{
    Board_Start();
    if (LAB >= 9) Display_Init();
    Nav_Reset(&nav,0,HAL_GetTick());
    if (LAB >= 3 && HAL_UART_Receive_IT(&huart1,&rx,1) != HAL_OK) Error_Handler();
}

static void ChangeMode(uint8_t next, uint32_t now)
{
    if (LAB >= 5) Motor((Wheels){0,0});
    Echo_Cancel();
    cm = -1;
    mode = next;
    changed = now;
    Nav_Reset(&nav,mode,now);
    if (LAB >= 6) Servo(90);
}

void Lab_Step(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t cmd = 0;
    if (LAB >= 3) cmd = ReadCommand(&now);
    if (cmd != mode) ChangeMode(cmd,now);
    if (LAB == 3) {
        HAL_GPIO_WritePin(LED_GPIO_Port,LED_Pin,mode ? GPIO_PIN_RESET : GPIO_PIN_SET);
    } else if (now-led_tick >= 500) {
        led_tick = now;
        HAL_GPIO_TogglePin(LED_GPIO_Port,LED_Pin);
    }
    if (LAB == 4) {
        __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,1800);
        __HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,3600);
    }
    if (LAB == 5 || LAB == 12) {
        if (mode <= 4 && now-changed >= 100) Motor(Manual(mode));
    }
    if (LAB == 6) Servo(mode == 3 ? 150 : mode == 4 ? 30 : 90);
    if (LAB >= 8) bits = Sensors();
    if (LAB >= 7 && mode == 0) Range_Step(now,&cm);
    if ((LAB == 10 || LAB == 12) && mode == 6 && now-trace_tick >= 10) {
        trace_tick = now;
        Track(&nav,bits,now);
        Motor(nav.out);
    }
    if ((LAB == 11 || LAB == 12) && mode == 5) {
        int fresh = NeedPing(&nav,now) && Range_Step(now,&cm);
        Avoid(&nav,fresh,cm,now);
        Servo(nav.angle);
        Motor(nav.out);
    }
    if (LAB >= 2) Print(now);
    if (LAB >= 9) Display_Step(now,mode,cm,bits,nav.phase);
}
