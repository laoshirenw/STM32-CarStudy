#include "board.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

static uint32_t clock_ms;
static uint8_t *mailbox;
static int reply, transmits, angle;
static Wheels actual;
UART_HandleTypeDef huart1;
TIM_HandleTypeDef htim3;
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *);
void HAL_UART_ErrorCallback(UART_HandleTypeDef *);
uint32_t HAL_GetTick(void){return clock_ms;}
int HAL_UART_Receive_IT(UART_HandleTypeDef *h,uint8_t *p,uint16_t n)
{
    assert(h==&huart1 && n==1);
    mailbox=p;
    return HAL_OK;
}
int HAL_UART_Transmit_IT(UART_HandleTypeDef *h,uint8_t *p,uint16_t n)
{
    assert(h==&huart1 && n>0 && *p=='L');
    ++transmits;
    return HAL_OK;
}
void HAL_UART_AbortReceive(UART_HandleTypeDef *h){assert(h==&huart1);}
void Error_Handler(void){abort();}
void Board_Start(void){}
void Display_Init(void){}
void Display_Step(uint32_t t,uint8_t c,int cm,uint8_t b,Phase s)
{(void)t;(void)c;(void)cm;(void)b;(void)s;}
void Motor(Wheels v){actual=v;}
void Servo(int a){angle=a;}
uint8_t Sensors(void){return 9;}
int Range_Step(uint32_t t,int *cm){(void)t;*cm=reply;return 1;}
void Echo_Cancel(void){}
static void rx(uint8_t byte)
{
    assert(mailbox);
    *mailbox=byte;
    mailbox=NULL;
    HAL_UART_RxCpltCallback(&huart1);
}
static void step(uint32_t t,int byte)
{
    clock_ms=t;
    if(byte>=0) rx((uint8_t)byte);
    Lab_Step();
}
static int stopped(void){return !actual.left && !actual.right;}
int main(void)
{
    Lab_Init();
    step(0,1); assert(stopped());
    step(100,-1); assert(actual.left==2400);
    step(599,-1); assert(!stopped());
    step(600,-1); assert(stopped());
    step(650,1); step(780,1); assert(!stopped());
    step(800,0x31); assert(stopped());
    step(1000,6); assert(actual.right==2800);
    rx(0); rx(1); step(1010,-1); assert(stopped());
    step(1200,5); step(1500,5); step(1700,5);
    reply=17;
    step(1710,5); assert(angle==150 && stopped());
    step(1740,0); assert(angle==90 && stopped());
    step(1900,4); step(2050,4); assert(actual.right==-2400);
    HAL_UART_ErrorCallback(&huart1); step(2051,-1); assert(stopped());
    step(2100,2); step(2210,-1); assert(actual.left==-2400 && transmits>0);
    puts("PASS session");
    return 0;
}
