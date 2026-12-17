#pragma once
#include "drive.h"
#include "main.h"
#include "tim.h"
#include "usart.h"
void Board_Start(void);
void Motor(Wheels v);
void Servo(int angle);
uint8_t Sensors(void);
void DelayUs(uint16_t us);
void Echo_Cancel(void);
int Range_Step(uint32_t now, int *cm);
int Display_Online(void);
void Display_Init(void);
void Display_Step(uint32_t now, uint8_t cmd, int cm, uint8_t bits, unsigned state);
