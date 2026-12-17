#include "drive.h"

uint8_t Command(uint8_t byte)
{
    return byte <= 6 ? byte : 0;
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
    if (degrees < 30) degrees = 30;
    if (degrees > 150) degrees = 150;
    uint32_t delta = (uint32_t)degrees * (SERVO_MAX - SERVO_MIN) / 180u;
    return (uint16_t)(SERVO_MIN + delta);
}

Wheels Manual(uint8_t cmd)
{
    const int k = HAND_PWM;
    switch (cmd) {
    case 1: return (Wheels){ k, k};
    case 2: return (Wheels){-k,-k};
    case 3: return (Wheels){-k, k};
    case 4: return (Wheels){ k,-k};
    default: return (Wheels){0,0};
    }
}

static void Enter(Nav *s, Phase next, uint32_t now, int left, int right)
{
    s->phase = next;
    s->since = now;
    s->out = (Wheels){left,right};
}

void Nav_Reset(Nav *s, uint8_t cmd, uint32_t now)
{
    *s = (Nav){CENTER, 0, 0, 0, 90, {0,0}};
    Enter(s, cmd == 6 ? FOLLOW : CENTER, now, 0, 0);
}

void Track(Nav *s, uint8_t bits, uint32_t now)
{
    uint32_t age = now - s->since;
    if (s->phase == FAULT) return;
    if (bits == 0 || bits == 15) {
        Enter(s, FAULT, now, 0, 0);
        return;
    }
    if (s->phase == ROLL) {
        if (age >= 200) Enter(s, HOLD, now, 0, 0);
        return;
    }
    if (s->phase == HOLD) {
        if (age >= 500) Enter(s, SEEK, now, 3000*s->turn, -3000*s->turn);
        return;
    }
    if (s->phase == SEEK) {
        if (age >= 1200) Enter(s, FAULT, now, 0, 0);
        else if (age >= 100 && bits == 9) Enter(s, FOLLOW, now, 0, 0);
        return;
    }
    if ((bits & 3) == 0 || (bits & 12) == 0) {
        s->turn = (bits & 3) == 0 ? 1 : -1;
        Enter(s, ROLL, now, 1800, 1800);
    } else if (bits == 14) s->out = (Wheels){3000,0};
    else if (bits == 7) s->out = (Wheels){0,3000};
    else if ((bits & 6) == 0) s->out = (Wheels){2800,2800};
    else if ((bits & 6) == 4) s->out = (Wheels){2500,0};
    else if ((bits & 6) == 2) s->out = (Wheels){0,2500};
    else Enter(s, FAULT, now, 0, 0);
}

int NeedPing(const Nav *s, uint32_t now)
{
    if (s->phase == FRONT) return 1;
    return (s->phase == LOOK_L || s->phase == LOOK_R) && now - s->since >= 500;
}

void Avoid(Nav *s, int fresh, int cm, uint32_t now)
{
    uint32_t age = now - s->since;
    if (fresh && cm < 0) {
        s->angle = 90;
        Enter(s, FAULT, now, 0, 0);
        return;
    }
    switch (s->phase) {
    case CENTER:
        if (age >= 500) Enter(s, FRONT, now, 0, 0);
        break;
    case FRONT:
        if (!fresh) break;
        if (cm <= 20) {
            s->angle = 150;
            Enter(s, LOOK_L, now, 0, 0);
        } else s->out = (Wheels){2800,2800};
        break;
    case LOOK_L:
        if (fresh) {
            s->left_cm = cm;
            s->angle = 30;
            Enter(s, LOOK_R, now, 0, 0);
        }
        break;
    case LOOK_R:
        if (fresh) {
            s->turn = s->left_cm >= cm ? -1 : 1;
            s->angle = 90;
            Enter(s, RECENTER, now, 0, 0);
        }
        break;
    case RECENTER:
        if (age >= 500) Enter(s, BACK, now, -2600, -2600);
        break;
    case BACK:
        if (age >= 500) Enter(s, BRAKE, now, 0, 0);
        break;
    case BRAKE:
        if (age >= 200) Enter(s, SPIN, now, 2500*s->turn, -2500*s->turn);
        break;
    case SPIN:
        if (age >= 600) Enter(s, FRONT, now, 0, 0);
        break;
    default: break;
    }
}
