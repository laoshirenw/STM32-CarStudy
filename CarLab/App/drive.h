#pragma once
#include "lab.h"
typedef struct { int left, right; } Wheels;
typedef enum {
    CENTER, FRONT, LOOK_L, LOOK_R, RECENTER, BACK, BRAKE, SPIN,
    FOLLOW, ROLL, HOLD, SEEK, FAULT
} Phase;
typedef struct {
    Phase phase;
    uint32_t since;
    int turn;
    int left_cm;
    int angle;
    Wheels out;
} Nav;
uint8_t Command(uint8_t byte);
uint16_t WidthUs(uint16_t start, uint16_t end);
int DistanceCm(uint16_t us);
uint16_t Pulse(int degrees);
Wheels Manual(uint8_t cmd);
void Nav_Reset(Nav *s, uint8_t cmd, uint32_t now);
void Track(Nav *s, uint8_t bits, uint32_t now);
int NeedPing(const Nav *s, uint32_t now);
void Avoid(Nav *s, int fresh, int cm, uint32_t now);
