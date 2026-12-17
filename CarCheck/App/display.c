#include "board.h"
#include <stdio.h>
#include <string.h>

static void Scl(GPIO_PinState v)
{
    HAL_GPIO_WritePin(GPIOA, OLED_SCL_Pin, v);
    DelayUs(4);
}

static void Sda(GPIO_PinState v)
{
    HAL_GPIO_WritePin(GPIOA, OLED_SDA_Pin, v);
    DelayUs(2);
}

static int WriteByte(uint8_t v)
{
    for (int i = 0; i < 8; i++) {
        Sda((v & 0x80) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        Scl(GPIO_PIN_SET);
        Scl(GPIO_PIN_RESET);
        v <<= 1;
    }
    Sda(GPIO_PIN_SET);
    Scl(GPIO_PIN_SET);
    int ack = HAL_GPIO_ReadPin(GPIOA, OLED_SCL_Pin) == GPIO_PIN_SET &&
              HAL_GPIO_ReadPin(GPIOA, OLED_SDA_Pin) == GPIO_PIN_RESET;
    Scl(GPIO_PIN_RESET);
    return ack;
}

static int Send(uint8_t control, const uint8_t *data, int count)
{
    Sda(GPIO_PIN_SET);
    Scl(GPIO_PIN_SET);
    int freeBus = HAL_GPIO_ReadPin(GPIOA, OLED_SDA_Pin) &&
                  HAL_GPIO_ReadPin(GPIOA, OLED_SCL_Pin);
    if (!freeBus) return 0;
    Sda(GPIO_PIN_RESET);
    Scl(GPIO_PIN_RESET);
    int ok = WriteByte(OLED_ADDR << 1) && WriteByte(control);
    for (int i = 0; i < count && ok; i++) {
        ok = WriteByte(data[i]);
    }
    Sda(GPIO_PIN_RESET);
    Scl(GPIO_PIN_SET);
    Sda(GPIO_PIN_SET);
    return ok;
}

static int RecoverBus(void)
{
    Sda(GPIO_PIN_SET);
    Scl(GPIO_PIN_SET);
    if (!HAL_GPIO_ReadPin(GPIOA, OLED_SCL_Pin)) return 0;
    if (HAL_GPIO_ReadPin(GPIOA, OLED_SDA_Pin)) return 1;

    for (int i = 0; i < 9; i++) {
        Scl(GPIO_PIN_RESET);
        Scl(GPIO_PIN_SET);
        if (!HAL_GPIO_ReadPin(GPIOA, OLED_SCL_Pin)) return 0;
        if (HAL_GPIO_ReadPin(GPIOA, OLED_SDA_Pin)) break;
    }
    Scl(GPIO_PIN_RESET);
    Sda(GPIO_PIN_RESET);
    Scl(GPIO_PIN_SET);
    Sda(GPIO_PIN_SET);
    return HAL_GPIO_ReadPin(GPIOA, OLED_SCL_Pin) &&
           HAL_GPIO_ReadPin(GPIOA, OLED_SDA_Pin);
}

static int Page(uint8_t page, uint8_t column, const uint8_t *pixels, int size)
{
    column += OLED_OFFSET;
    uint8_t pos[] = {0xb0 | page, column & 15u, 0x10 | (column >> 4)};
    return Send(0, pos, 3) && Send(0x40, pixels, size);
}

static const char symbols[] = "0123456789-ACDEHILMNOPRSTUXG";
static const uint8_t font[][5] = {
    {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
    {54,73,73,73,54},{6,73,73,41,30},{8,8,8,8,8},{126,9,9,9,126},
    {62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,8,8,8,127},
    {0,65,127,65,0},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},
    {62,65,65,65,62},{127,9,9,9,6},{127,9,25,41,70},{38,73,73,73,50},
    {1,1,127,1,1},{63,64,64,64,63},{99,20,8,20,99},{62,65,73,73,122}
};
enum { POWER_UP, RETRY, CLEAR, TURN_ON, READY };
enum { RETRY_MS = 1000, ROW_MS = 50, CHUNK = 24 };
static uint8_t stage, row, column;
static uint32_t last;
static uint8_t pixels[72];

int Display_Online(void)
{
    return stage == READY;
}

void Display_Init(void)
{
    stage = POWER_UP;
    last = HAL_GetTick();
    row = column = 0;
}

static void Offline(uint32_t now)
{
    stage = RETRY;
    last = now;
    row = column = 0;
}

static void StartStep(uint32_t now)
{
    static const uint8_t init[] = {0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
        0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x9f,0xd9,0xf1,0xdb,0x30,0xa4,0xa6};
    static const uint8_t blank[16] = {0};
    static const uint8_t on = 0xaf;

    if (stage == POWER_UP || stage == RETRY) {
        uint32_t wait_ms = RETRY_MS;
        if (stage == POWER_UP) wait_ms = 100;
        if (now - last < wait_ms) return;
        if (!RecoverBus() || !Send(0, init, sizeof init)) {
            Offline(now);
            return;
        }
        stage = CLEAR;
    } else if (stage == CLEAR) {
        if (!Page(row, column, blank, sizeof blank)) {
            Offline(now);
            return;
        }
        column += sizeof blank;
        if (column == 128) {
            column = 0;
            row++;
            if (row == 8) stage = TURN_ON;
        }
    } else if (stage == TURN_ON) {
        if (!Send(0, &on, 1)) {
            Offline(now);
            return;
        }
        stage = READY;
        row = column = 0;
        last = now - ROW_MS;
    }
}

static void DrawRow(uint8_t cmd, int cm, uint8_t bits, unsigned state)
{
    char text[20];
    char track_text[5];
    memset(pixels, 0, sizeof pixels);

    switch (row) {
    case 0:
        if (cmd == CMD_STOP) strcpy(text, "IDLE");
        else if (cmd == CMD_AVOID || cmd == CMD_TRACK) snprintf(text, sizeof text, "ST %02u", state);
        else if (cmd == TEST_ALL && state == TEST_DONE) strcpy(text, "TEST END");
        else if (cmd == TEST_ALL) snprintf(text, sizeof text, "TEST %02u", state);
        else strcpy(text, "TEST");
        break;
    case 1:
        snprintf(text, sizeof text, "RX  %02X  G%u", (unsigned)cmd, (unsigned)Check_Gear());
        break;
    case 2:
        if (cm < 0) strcpy(text, "SR  --- CM");
        else snprintf(text, sizeof text, "SR  %03d CM", cm);
        break;
    default:
        TrackText(bits, track_text);
        snprintf(text, sizeof text, "TR  %s", track_text);
        break;
    }

    for (int i = 0; i < 12 && text[i]; i++) {
        const char *symbol = strchr(symbols, text[i]);
        if (symbol == NULL) continue;
        int index = (int)(symbol - symbols);
        memcpy(&pixels[6 * i], font[index], 5);
    }
}

void Display_Step(uint32_t now, uint8_t cmd, int cm, uint8_t bits, unsigned state)
{
    if (stage != READY) {
        StartStep(now);
        return;
    }
    if (!column) {
        if (now - last < ROW_MS) return;
        last = now;
        DrawRow(cmd, cm, bits, state);
    }
    if (!Page((uint8_t)(2*row), column, &pixels[column], CHUNK)) {
        Offline(now);
        return;
    }
    column += CHUNK;
    if (column == sizeof pixels) {
        column = 0;
        row++;
        if (row == 4) row = 0;
    }
}
