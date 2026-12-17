#pragma once
#include <stdint.h>

#define TEST_LINK_MS 600u
#define DIRECTION_GAP_MS 100u
#define HAND_PWM 2400
#define HAND_LOW_PERCENT 80
#define HAND_HIGH_PERCENT 150
#define AUTO_LOW_PERCENT 85
#define AUTO_HIGH_PERCENT 115
#define TEST_PWM 2400
#define LINE_XOR 0u
#define SERVO_LEFT_DEG 150
#define SERVO_CENTER_DEG 90
#define SERVO_RIGHT_DEG 30
#define SERVO_MIN 50u
#define SERVO_MAX 250u
#define OLED_ADDR 0x3Cu
#define OLED_OFFSET 0u

enum {
    CMD_STOP = 0x00,
    CMD_FORWARD = 0x01,
    CMD_BACKWARD = 0x02,
    CMD_LEFT = 0x03,
    CMD_RIGHT = 0x04,
    CMD_AVOID = 0x05,
    CMD_TRACK = 0x06,
    GEAR_LOW = 0x07, GEAR_MEDIUM = 0x08, GEAR_HIGH = 0x09,
    TEST_L = 0x10, TEST_R = 0x11, PAN_L = 0x20, PAN_R = 0x21,
    TEST_ALL = 0xA5
};

enum {
    TEST_DONE = 11,
    TRACK_UPDATE_MS = 10,
    REPORT_MS = 200,
    WATCHDOG_REFRESH_MS = 50
};

void TrackText(uint8_t pattern, char text[5]);
uint8_t Check_Gear(void);
void Check_Init(void);
void Check_Step(void);
