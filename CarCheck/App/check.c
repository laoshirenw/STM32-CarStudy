#include "board.h"
#include "iwdg.h"
#include <stdio.h>

static uint8_t rx_byte;
static volatile uint8_t last_byte;
static volatile uint8_t requested_mode;
static volatile uint8_t selected_gear = GEAR_MEDIUM;
static volatile uint8_t stop_pending;
static volatile uint8_t rx_fault;
static volatile uint32_t received_at;
static volatile uint32_t packets;
static volatile uint32_t errors;

static uint8_t mode;
static uint8_t gear = GEAR_MEDIUM;
static uint32_t mode_started_at;
static uint32_t stopped_at;
static uint32_t speed_tick;
static int speed_percent;

static Nav nav;
static Wheels request;
static int distance_cm = -1;
static int angle = SERVO_CENTER_DEG;
static unsigned state;
static uint8_t pattern;
static uint8_t previous_pattern;
static uint8_t seen;
static uint32_t trace_tick;

static uint32_t print_tick;
static uint32_t last_refresh;
static unsigned watchdog_reset;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != &huart1) return;
    last_byte = rx_byte;
    ++packets;
    if (rx_byte == GEAR_LOW || rx_byte == GEAR_MEDIUM || rx_byte == GEAR_HIGH) {
        selected_gear = rx_byte;
    } else {
        requested_mode = Command(rx_byte);
        if (requested_mode == CMD_STOP) stop_pending = 1;
        received_at = HAL_GetTick();
    }
    if (HAL_UART_Receive_IT(&huart1, &rx_byte, 1) != HAL_OK) {
        ++errors;
        rx_fault = 1;
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart != &huart1) return;
    ++errors;
    requested_mode = CMD_STOP;
    stop_pending = 1;
    rx_fault = 1;
}

static uint8_t ReadCommand(uint32_t *now)
{
    uint32_t saved = __get_PRIMASK();
    __disable_irq();
    *now = HAL_GetTick();
    gear = selected_gear;
    uint8_t test_expired = requested_mode >= TEST_L && *now - received_at >= TEST_LINK_MS;
    if (rx_fault || test_expired) requested_mode = CMD_STOP;
    uint8_t cmd = requested_mode;
    if (stop_pending) cmd = CMD_STOP;
    stop_pending = 0;
    __set_PRIMASK(saved);

    if (rx_fault) {
        HAL_UART_AbortReceive(&huart1);
        rx_fault = 0;
        if (HAL_UART_Receive_IT(&huart1, &rx_byte, 1) != HAL_OK) rx_fault = 1;
        return CMD_STOP;
    }
    return cmd;
}

uint8_t Check_Gear(void)
{
    return (uint8_t)(gear - GEAR_LOW + 1);
}

static int GearPercent(void)
{
    if (mode == CMD_AVOID || mode == CMD_TRACK) {
        if (gear == GEAR_LOW) return AUTO_LOW_PERCENT;
        if (gear == GEAR_HIGH) return AUTO_HIGH_PERCENT;
    } else if (mode >= CMD_FORWARD && mode <= CMD_RIGHT) {
        if (gear == GEAR_LOW) return HAND_LOW_PERCENT;
        if (gear == GEAR_HIGH) return HAND_HIGH_PERCENT;
    }
    return 100;
}

static void ApplyGear(uint32_t now)
{
    if (mode < CMD_FORWARD || mode > CMD_TRACK) return;
    if (mode == CMD_AVOID && nav.phase != FRONT) return;

    int target = GearPercent();
    if (request.left == 0 && request.right == 0) {
        speed_percent = target;
        speed_tick = now;
        return;
    }
    if (now - speed_tick >= 10u) {
        int delta = target - speed_percent;
        if (delta > 5) delta = 5;
        if (delta < -5) delta = -5;
        speed_percent += delta;
        speed_tick = now;
    }
    request.left = request.left * speed_percent / 100;
    request.right = request.right * speed_percent / 100;
}

static void ChangeMode(uint8_t cmd, uint32_t now)
{
    if (request.left || request.right) stopped_at = now;
    request = (Wheels){0, 0};
    Motor(request);
    Echo_Cancel();
    mode = cmd;
    speed_percent = GearPercent();
    speed_tick = now;
    mode_started_at = now;
    trace_tick = now;
    distance_cm = -1;
    state = 0;
    angle = SERVO_CENTER_DEG;
    Servo(angle);
    Nav_Reset(&nav, cmd, now);
}

typedef struct {
    uint16_t until;
    int16_t left, right;
    uint8_t degrees;
} TestStep;

static const TestStep sequence[] = {
    { 800,         0,         0, 120},
    {1600,         0,         0,  60},
    {2400,         0,         0,  90},
    {2800,  TEST_PWM,         0,  90},
    {3200,         0,         0,  90},
    {3600,         0,  TEST_PWM,  90},
    {4000,         0,         0,  90},
    {4400, -TEST_PWM,         0,  90},
    {4800,         0,         0,  90},
    {5200,         0, -TEST_PWM,  90}
};

static void TestSequence(uint32_t age)
{
    if (state == TEST_DONE) return;
    unsigned count = sizeof sequence / sizeof sequence[0];
    for (unsigned i = 0; i < count; i++) {
        if (age < sequence[i].until) {
            state = i + 1;
            angle = sequence[i].degrees;
            request = (Wheels){sequence[i].left, sequence[i].right};
            return;
        }
    }
    state = TEST_DONE;
}

static void RunAvoidance(uint32_t now)
{
    int new_sample = 0;
    if (NeedPing(&nav, now)) {
        new_sample = Range_Step(now, &distance_cm);
    }

    Avoid(&nav, new_sample, distance_cm, now);
    state = nav.phase;
    angle = nav.angle;
    request = nav.out;
}

static void RunTracking(uint32_t now)
{
    if (now - mode_started_at >= 100 && now - trace_tick >= TRACK_UPDATE_MS) {
        trace_tick = now;
        Track(&nav, pattern, now);
    }
    state = nav.phase;
    request = nav.out;
}

static void RunMode(uint32_t now)
{
    uint32_t elapsed = now - mode_started_at;
    request = (Wheels){0, 0};
    angle = SERVO_CENTER_DEG;

    if (mode != CMD_AVOID) Range_Step(now, &distance_cm);

    switch (mode) {
    case CMD_FORWARD:
    case CMD_BACKWARD:
    case CMD_LEFT:
    case CMD_RIGHT:
        if (elapsed >= DIRECTION_GAP_MS || now - stopped_at >= DIRECTION_GAP_MS) {
            request = Manual(mode);
        }
        break;
    case CMD_AVOID:
        RunAvoidance(now);
        break;
    case CMD_TRACK:
        RunTracking(now);
        break;
    case TEST_L:
    case TEST_R:
        if (elapsed >= 100 && elapsed < 500 && state == 0) {
            if (mode == TEST_L) request.left = TEST_PWM;
            else request.right = TEST_PWM;
        }
        if (elapsed >= 500) state = TEST_DONE;
        break;
    case PAN_L:
        angle = 120;
        break;
    case PAN_R:
        angle = 60;
        break;
    case TEST_ALL:
        TestSequence(elapsed);
        break;
    default:
        break;
    }
}

void TrackText(uint8_t value, char text[5])
{
    for (int i = 3; i >= 0; i--) {
        text[i] = (char)('0' + value % 2);
        value = value / 2;
    }
    text[4] = '\0';
}

static void Report(uint32_t now)
{
    static char text[160];
    char track_text[5], seen_text[5];
    if (now - print_tick < REPORT_MS || huart1.gState != HAL_UART_STATE_READY) return;
    print_tick = now;
    TrackText(pattern, track_text);
    TrackText(seen, seen_text);

    int n = snprintf(text, sizeof text,
        "RX=%02X CMD=%02X N=%lu GEAR=%u ST=%02u CM=%d TR=%s SEEN=%s "
        "OLED=%d DEG=%d L=%d R=%d ERR=%lu WDG=%u\r\n",
        (unsigned)last_byte, (unsigned)mode, (unsigned long)packets, (unsigned)Check_Gear(), state, distance_cm,
        track_text, seen_text,
        Display_Online(), angle, request.left, request.right, (unsigned long)errors, watchdog_reset);
    if (n > 0 && n < (int)sizeof text) {
        HAL_UART_Transmit_IT(&huart1, (uint8_t *)text, (uint16_t)n);
    }
}

void Check_Init(void)
{
    watchdog_reset = __HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET;
    __HAL_RCC_CLEAR_RESET_FLAGS();
    last_refresh = HAL_GetTick();
    Board_Start();
    stopped_at = HAL_GetTick() - DIRECTION_GAP_MS;
    ChangeMode(CMD_STOP, HAL_GetTick());
    Display_Init();
    previous_pattern = Sensors();
    if (HAL_UART_Receive_IT(&huart1, &rx_byte, 1) != HAL_OK) rx_fault = 1;
}

static void ReadTrackSensors(void)
{
    pattern = Sensors();
    uint8_t changed_bits = previous_pattern ^ pattern;
    seen = seen | changed_bits;
    previous_pattern = pattern;
}

static void RefreshWatchdog(void)
{
    uint32_t now = HAL_GetTick();
    if (now - last_refresh < WATCHDOG_REFRESH_MS) return;

    if (HAL_IWDG_Refresh(&hiwdg) != HAL_OK) {
        Motor((Wheels){0, 0});
        Error_Handler();
    }
    last_refresh = now;
}

void Check_Step(void)
{
    uint32_t now;
    uint8_t cmd = ReadCommand(&now);
    if (cmd != mode) ChangeMode(cmd, now);

    ReadTrackSensors();
    RunMode(now);
    ApplyGear(now);

    if (stop_pending || rx_fault) ChangeMode(CMD_STOP, now);
    Motor(request);
    Servo(angle);

    Display_Step(now, mode, distance_cm, pattern, state);
    Report(now);
    RefreshWatchdog();
}
