#pragma once
#include "check.h"

enum {
    TRACK_CRUISE_PWM = 2800,
    TRACK_OUTER_PWM = 3000,
    TRACK_INNER_PWM = 1800,
    TRACK_EDGE_PWM = 1000,
    TRACK_PWM_STEP = 400,
    LINE_GAP_MS = 120,
    TURN_MEMORY_MS = 100,
    CURVE_GAP_MS = 500,
    CORNER_MIN_MS = 80,
    CORNER_ROLL_MS = 120,
    SEEK_WHITE_LIMIT_MS = 600,
    SEEK_TIMEOUT_MS = 1200,
    AVOID_FORWARD_PWM = 2800,
    AVOID_REVERSE_PWM = 2600,
    AVOID_TURN_PWM = 2500,
    AVOID_STOP_CM = 20,
    AVOID_SETTLE_MS = 500,
    AVOID_RETRY_MS = 50,
    AVOID_SIDE_TRIES = 3,
    AVOID_CONFIRM = 2,
    AVOID_MAX_PANS = 2,
    AVOID_BACK_MS = 500,
    AVOID_CORNER_BACK_MS = 300,
    AVOID_BRAKE_MS = 200,
    AVOID_SPIN_MS = 360,  // 每段车身右转的时间，单位 ms。舵机角度在 check.h 设置。
    AVOID_MAX_SPINS = 4,
    AVOID_CLEAR_RUN_MS = 1000
};

typedef struct {
    int left;
    int right;
} Wheels;

typedef enum {
    CENTER = 0,
    FRONT = 1,
    LOOK_L = 2,
    LOOK_R = 3,
    RECENTER = 4,
    BACK = 5,
    BRAKE = 6,
    SPIN = 7,
    FOLLOW = 8,
    ROLL = 9,
    SEEK = 11,
    FAULT = 12,
    WAIT_LINE = 13,
    GAP = 14,
    RESCAN = 15,
    RETRY_ECHO = 16,
    WAIT_CLEAR = 17
} Phase;

typedef struct {
    Phase phase;
    uint32_t since;
    uint32_t last_line_at;
    uint32_t turn_at;
    int turn;
    int inner_pwm;
    int left_cm;
    int angle;
    Wheels out;
    uint8_t line_bits;
    uint8_t ambiguous_line;
    uint8_t stable_samples;
    uint8_t scan_tries;
    uint8_t pan_count;
    uint8_t spin_count;
    uint16_t back_ms;
} Nav;

uint8_t Command(uint8_t byte);
uint16_t WidthUs(uint16_t start, uint16_t end);
int DistanceCm(uint16_t us);
uint16_t Pulse(int degrees);
Wheels Manual(uint8_t cmd);
void Nav_Reset(Nav *nav, uint8_t cmd, uint32_t now);
void Track(Nav *nav, uint8_t pattern, uint32_t now);
int NeedPing(const Nav *nav, uint32_t now);
void Avoid(Nav *nav, int new_sample, int distance_cm, uint32_t now);
