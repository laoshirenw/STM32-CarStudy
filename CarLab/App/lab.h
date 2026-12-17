#pragma once
#include <stdint.h>
#ifndef LAB
#define LAB 1
#endif
#if LAB < 1 || LAB > 12
#error "Choose LAB 1..12"
#endif
#define LINK_MS 600u
#define HAND_PWM 2400
#define LINE_XOR 0u
#define SERVO_MIN 50u
#define SERVO_MAX 250u
#define OLED_ADDR 0x3Cu
#define OLED_OFFSET 0u
void Lab_Init(void);
void Lab_Step(void);
