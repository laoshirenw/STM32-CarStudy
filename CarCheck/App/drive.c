#include "drive.h"

uint8_t Command(uint8_t byte)
{
    if (byte <= CMD_TRACK) return byte;

    switch (byte) {
    case TEST_L:
    case TEST_R:
    case PAN_L:
    case PAN_R:
    case TEST_ALL:
        return byte;
    default:
        return CMD_STOP;
    }
}

uint16_t WidthUs(uint16_t start, uint16_t end)
{
    return (uint16_t)(end - start);
}

int DistanceCm(uint16_t us)
{
    if (us < 116 || us > 23200) return -1;
    return (us + 29u) / 58u;
}

uint16_t Pulse(int degrees)
{
    if (degrees < SERVO_RIGHT_DEG) degrees = SERVO_RIGHT_DEG;
    if (degrees > SERVO_LEFT_DEG) degrees = SERVO_LEFT_DEG;
    uint32_t delta = (uint32_t)degrees * (SERVO_MAX - SERVO_MIN) / 180u;
    return (uint16_t)(SERVO_MIN + delta);
}

Wheels Manual(uint8_t cmd)
{
    switch (cmd) {
    case CMD_FORWARD:  return (Wheels){ HAND_PWM,  HAND_PWM};
    case CMD_BACKWARD: return (Wheels){-HAND_PWM, -HAND_PWM};
    case CMD_LEFT:     return (Wheels){-HAND_PWM,  HAND_PWM};
    case CMD_RIGHT:    return (Wheels){ HAND_PWM, -HAND_PWM};
    default:           return (Wheels){0, 0};
    }
}

static void Enter(Nav *nav, Phase next, uint32_t now, int left, int right)
{
    nav->phase = next;
    nav->since = now;
    nav->out = (Wheels){left, right};
}

void Nav_Reset(Nav *nav, uint8_t cmd, uint32_t now)
{
    *nav = (Nav){0};
    nav->angle = SERVO_CENTER_DEG;
    if (cmd == CMD_TRACK) {
        Enter(nav, FOLLOW, now, 0, 0);
    } else {
        Enter(nav, CENTER, now, 0, 0);
    }
}

enum { TURN_LEFT = -1, STRAIGHT = 0, TURN_RIGHT = 1 };

enum {
    TR_0000 = 0,  TR_0001 = 1,  TR_0010 = 2,  TR_0011 = 3,
    TR_0100 = 4,  TR_0101 = 5,  TR_0110 = 6,  TR_0111 = 7,
    TR_1000 = 8,  TR_1001 = 9,  TR_1010 = 10, TR_1011 = 11,
    TR_1100 = 12, TR_1101 = 13, TR_1110 = 14, TR_1111 = 15
};

static void WaitForLine(Nav *nav, uint32_t now)
{
    nav->turn = STRAIGHT;
    nav->stable_samples = 0;
    Enter(nav, WAIT_LINE, now, 0, 0);
}

static int StepWheel(int current, int target)
{
    if ((current < 0 && target >= 0) || (current > 0 && target < 0)) return 0;
    if (target > current + TRACK_PWM_STEP) return current + TRACK_PWM_STEP;
    if (target < current - TRACK_PWM_STEP) return current - TRACK_PWM_STEP;
    return target;
}

static void Steer(Nav *nav, int direction, int inner_pwm)
{
    int left = inner_pwm;
    int right = inner_pwm;
    if (direction == TURN_RIGHT) left = TRACK_OUTER_PWM;
    if (direction == TURN_LEFT) right = TRACK_OUTER_PWM;

    if (nav->out.left != 0 || nav->out.right != 0) {
        left = StepWheel(nav->out.left, left);
        right = StepWheel(nav->out.right, right);
    }
    nav->out = (Wheels){left, right};
}

static void FollowLine(Nav *nav, uint8_t pattern, uint32_t now)
{
    int direction;
    nav->phase = FOLLOW;
    nav->last_line_at = now;
    nav->line_bits = pattern;
    nav->stable_samples = 0;

    switch (pattern) {
    case TR_1001:
        if (now - nav->turn_at >= TURN_MEMORY_MS) nav->turn = STRAIGHT;
        Steer(nav, STRAIGHT, TRACK_CRUISE_PWM);
        return;
    case TR_1101:
    case TR_1110:
    case TR_0101:
        direction = TURN_RIGHT;
        break;
    case TR_1011:
    case TR_0111:
    case TR_1010:
        direction = TURN_LEFT;
        break;
    default:
        WaitForLine(nav, now);
        return;
    }

    nav->turn = direction;
    nav->turn_at = now;
    if (pattern == TR_0101 || pattern == TR_1010) nav->turn = STRAIGHT;

    nav->inner_pwm = TRACK_INNER_PWM;
    if (pattern == TR_0111 || pattern == TR_1110) nav->inner_pwm = TRACK_EDGE_PWM;
    Steer(nav, direction, nav->inner_pwm);
}

static void StartCorner(Nav *nav, int direction, uint32_t now)
{
    nav->turn = direction;
    nav->turn_at = now;
    nav->phase = ROLL;
    nav->since = now;
    nav->stable_samples = 0;
    Steer(nav, direction, 0);
}

static void CornerStep(Nav *nav, uint8_t pattern, uint32_t now)
{
    uint32_t age = now - nav->since;
    if (nav->phase == SEEK) {
        if (age >= SEEK_TIMEOUT_MS) {
            Enter(nav, FAULT, now, 0, 0);
            return;
        }
        if (pattern != TR_1111) nav->last_line_at = now;
        if (now - nav->last_line_at >= SEEK_WHITE_LIMIT_MS) {
            WaitForLine(nav, now);
            return;
        }
    }

    // 入弯时可能再次扫到原来的直线。先完成最短转向，再连续确认新线。
    int can_exit = nav->phase == SEEK || age >= CORNER_MIN_MS;
    int near_center = pattern == TR_1001 || pattern == TR_1011 || pattern == TR_1101;
    // 原地找线时可能直接越过中间两路。若对侧外探头连续见线，改为反向纠偏。
    int crossed = nav->phase == SEEK &&
                  ((nav->turn == TURN_LEFT && pattern == TR_1110) ||
                   (nav->turn == TURN_RIGHT && pattern == TR_0111));
    if (can_exit && (near_center || crossed)) {
        int changed_side = nav->line_bits != TR_1001 && pattern != TR_1001;
        if (nav->line_bits != pattern && (crossed || changed_side)) {
            nav->stable_samples = 0;
        }
        nav->line_bits = pattern;
        nav->stable_samples++;
        if (nav->stable_samples >= 2) {
            FollowLine(nav, pattern, now);
            return;
        }
    } else {
        nav->stable_samples = 0;
    }

    if (nav->phase == ROLL && age >= CORNER_ROLL_MS) {
        nav->phase = SEEK;
        nav->since = now;
        nav->last_line_at = now;
    }
    if (nav->phase == SEEK) {
        Steer(nav, nav->turn, -TRACK_OUTER_PWM);
    } else {
        Steer(nav, nav->turn, 0);
    }
}

static void BridgeGap(Nav *nav, uint32_t now)
{
    uint32_t age = now - nav->last_line_at;
    uint32_t limit = LINE_GAP_MS;
    if (nav->turn != STRAIGHT) limit = CURVE_GAP_MS;

    int stopped = nav->out.left == 0 && nav->out.right == 0;
    if (nav->phase == WAIT_LINE || stopped || age >= limit) {
        WaitForLine(nav, now);
        return;
    }

    nav->phase = GAP;
    if (age >= LINE_GAP_MS) {
        Steer(nav, nav->turn, 0);
    } else if (nav->line_bits == 9) {
        Steer(nav, STRAIGHT, TRACK_CRUISE_PWM);
    } else if (nav->turn != STRAIGHT) {
        Steer(nav, nav->turn, nav->inner_pwm);
    }
}

static uint8_t RecoveryPattern(uint8_t pattern)
{
    // 同侧的内外探头交替见线，也能连续确认纠偏方向。
    if (pattern == TR_1110) return TR_1101;
    if (pattern == TR_0111) return TR_1011;
    return pattern;
}

void Track(Nav *nav, uint8_t pattern, uint32_t now)
{
    enum { RECOVERY_SAMPLES = 3 };
    if (nav->phase == FAULT) return;
    if (pattern == TR_0000 || pattern == TR_0110) {
        if (nav->ambiguous_line || (nav->out.left == 0 && nav->out.right == 0)) {
            WaitForLine(nav, now);
            return;
        }
        // 行驶中只容忍一次异常，按丢线处理，不能延长搜线或过弯时限。
        nav->ambiguous_line = 1;
        pattern = TR_1111;
    } else {
        nav->ambiguous_line = 0;
    }
    if (nav->phase == ROLL || nav->phase == SEEK) {
        CornerStep(nav, pattern, now);
        return;
    }
    if (pattern == TR_1111) {
        BridgeGap(nav, now);
        return;
    }
    if (nav->phase == WAIT_LINE) {
        uint8_t recovery = RecoveryPattern(pattern);
        if (recovery != nav->line_bits) {
            nav->line_bits = recovery;
            nav->stable_samples = 0;
        }
        nav->stable_samples++;
        if (nav->stable_samples < RECOVERY_SAMPLES) return;
        nav->stable_samples = 0;
    }

    switch (pattern) {
    case TR_0001:
    case TR_0010:
    case TR_0011:
        StartCorner(nav, TURN_LEFT, now);
        break;
    case TR_0100:
    case TR_1000:
    case TR_1100:
        StartCorner(nav, TURN_RIGHT, now);
        break;
    default:
        FollowLine(nav, pattern, now);
        break;
    }
}

int NeedPing(const Nav *nav, uint32_t now)
{
    if (nav->phase == FRONT || nav->phase == WAIT_CLEAR) return 1;
    if (nav->phase == LOOK_L || nav->phase == LOOK_R) {
        return now - nav->since >= AVOID_SETTLE_MS;
    }
    return 0;
}

static void StopAndLook(Nav *nav, Phase next, uint32_t now)
{
    nav->stable_samples = 0;
    nav->scan_tries = 0;
    if (next != LOOK_R) nav->left_cm = -1;

    if (next == LOOK_L) {
        nav->angle = SERVO_LEFT_DEG;
        nav->pan_count++;
    } else if (next == LOOK_R) {
        nav->angle = SERVO_RIGHT_DEG;
        nav->pan_count++;
    } else {
        nav->angle = SERVO_CENTER_DEG;
    }
    Enter(nav, next, now, 0, 0);
}

static int ClearConfirmed(Nav *nav, int distance_cm)
{
    if (distance_cm <= AVOID_STOP_CM) {
        nav->stable_samples = 0;
    } else if (nav->stable_samples < AVOID_CONFIRM) {
        nav->stable_samples++;
    }
    return nav->stable_samples >= AVOID_CONFIRM;
}

static void BeginBack(Nav *nav, uint32_t now, uint16_t duration_ms)
{
    nav->pan_count = 0;
    nav->back_ms = duration_ms;
    Enter(nav, BACK, now, -AVOID_REVERSE_PWM, -AVOID_REVERSE_PWM);
}

static void FrontBlocked(Nav *nav, uint32_t now)
{
    if (nav->spin_count >= AVOID_MAX_SPINS) {
        StopAndLook(nav, WAIT_CLEAR, now);
    } else if (nav->spin_count > 0) {
        StopAndLook(nav, BRAKE, now);
    } else if (nav->pan_count >= AVOID_MAX_PANS) {
        BeginBack(nav, now, AVOID_CORNER_BACK_MS);
    } else {
        StopAndLook(nav, LOOK_L, now);
    }
}

static void CheckFront(Nav *nav, int distance_cm, uint32_t now)
{
    if (distance_cm < 0) {
        StopAndLook(nav, RETRY_ECHO, now);
        return;
    }
    if (distance_cm <= AVOID_STOP_CM) {
        FrontBlocked(nav, now);
        return;
    }
    if (!ClearConfirmed(nav, distance_cm)) return;

    nav->pan_count = 0;
    if (nav->out.left == 0) {
        Enter(nav, FRONT, now, AVOID_FORWARD_PWM, AVOID_FORWARD_PWM);
    } else if (now - nav->since >= AVOID_CLEAR_RUN_MS) {
        nav->spin_count = 0;
    }
}

static void CheckSide(Nav *nav, int distance_cm, uint32_t now)
{
    nav->scan_tries++;
    int blocked = distance_cm >= 0 && distance_cm <= AVOID_STOP_CM;
    if (!blocked && !ClearConfirmed(nav, distance_cm)) {
        if (nav->scan_tries < AVOID_SIDE_TRIES) return;
        distance_cm = -1;
    }

    if (nav->phase == LOOK_L) {
        nav->left_cm = distance_cm;
        StopAndLook(nav, LOOK_R, now);
        return;
    }

    int missing_echo = nav->left_cm < 0 || distance_cm < 0;
    int both_blocked = nav->left_cm <= AVOID_STOP_CM && distance_cm <= AVOID_STOP_CM;
    if (missing_echo || both_blocked) {
        StopAndLook(nav, RESCAN, now);
    } else {
        StopAndLook(nav, RECENTER, now);
    }
}

void Avoid(Nav *nav, int new_sample, int distance_cm, uint32_t now)
{
    uint32_t elapsed = now - nav->since;

    switch (nav->phase) {
    case CENTER:
    case RESCAN:
        if (elapsed >= AVOID_SETTLE_MS) StopAndLook(nav, FRONT, now);
        break;
    case RETRY_ECHO:
        if (elapsed >= AVOID_RETRY_MS) StopAndLook(nav, FRONT, now);
        break;
    case FRONT:
    case WAIT_CLEAR:
        if (new_sample) CheckFront(nav, distance_cm, now);
        break;
    case LOOK_L:
    case LOOK_R:
        if (new_sample) CheckSide(nav, distance_cm, now);
        break;
    case RECENTER:
        if (elapsed >= AVOID_SETTLE_MS) BeginBack(nav, now, AVOID_BACK_MS);
        break;
    case BACK:
        if (elapsed >= nav->back_ms) Enter(nav, BRAKE, now, 0, 0);
        break;
    case BRAKE:
        if (elapsed >= AVOID_BRAKE_MS) {
            nav->spin_count++;
            Enter(nav, SPIN, now, AVOID_TURN_PWM, -AVOID_TURN_PWM);
        }
        break;
    case SPIN:
        if (elapsed >= AVOID_SPIN_MS) StopAndLook(nav, FRONT, now);
        break;
    default:
        break;
    }
}
