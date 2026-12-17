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

static int Byte(uint8_t v)
{
    for (int i=0; i<8; ++i) {
        Sda((v & 0x80) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        Scl(GPIO_PIN_SET);
        Scl(GPIO_PIN_RESET);
        v <<= 1;
    }
    Sda(GPIO_PIN_SET);
    Scl(GPIO_PIN_SET);
    int ack = HAL_GPIO_ReadPin(GPIOA, OLED_SDA_Pin) == GPIO_PIN_RESET;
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
    int ok = Byte(OLED_ADDR << 1) && Byte(control);
    for (int i=0; ok && i<count; ++i) ok = Byte(data[i]);
    Sda(GPIO_PIN_RESET);
    Scl(GPIO_PIN_SET);
    Sda(GPIO_PIN_SET);
    return ok;
}

static int Page(uint8_t page, uint8_t *pixels, int size)
{
    uint8_t pos[] = {0xb0 | page, OLED_OFFSET & 15u, 0x10 | (OLED_OFFSET >> 4)};
    return Send(0, pos, 3) && Send(0x40, pixels, size);
}

static const char symbols[] = "0123456789-ACDEHILMNOPRSTUX";
static const uint8_t font[][5] = {
    {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
    {54,73,73,73,54},{6,73,73,41,30},{8,8,8,8,8},{126,9,9,9,126},
    {62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,8,8,8,127},
    {0,65,127,65,0},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},
    {62,65,65,65,62},{127,9,9,9,6},{127,9,25,41,70},{38,73,73,73,50},
    {1,1,127,1,1},{63,64,64,64,63},{99,20,8,20,99}
};
static int online;

void Display_Init(void)
{
    const uint8_t init[] = {0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,
        0x20,2,0xa1,0xc8,0xda,0x12,0x81,0x9f,0xd9,0xf1,0xdb,0x30,0xa4,0xa6};
    uint8_t blank[128] = {0};
    const uint8_t on = 0xaf;
    HAL_Delay(100);
    if (!Send(0,init,sizeof init)) return;
    for (int i=0; i<8; ++i) if (!Page(i,blank,128)) return;
    online = Send(0,&on,1);
}

void Display_Step(uint32_t now, uint8_t cmd, int cm, uint8_t bits, Phase phase)
{
    static uint32_t last;
    static uint8_t row;
    if (!online || now-last < 50) return;
    last = now;
    char text[20];
    uint8_t pixels[72] = {0};
    switch (row) {
    case 0: snprintf(text,sizeof text,"HAL  ST %02u",(unsigned)phase); break;
    case 1: snprintf(text,sizeof text,"RX  %02u",(unsigned)cmd); break;
    case 2:
        if (cm < 0) strcpy(text,"SR  --- CM");
        else snprintf(text,sizeof text,"SR  %03d CM",cm);
        break;
    default: snprintf(text,sizeof text,"TR  %d%d%d%d",bits>>3,(bits>>2)&1,(bits>>1)&1,bits&1);
    }
    for (int i=0; i<12 && text[i]; ++i) {
        const char *q = strchr(symbols,text[i]);
        if (q) memcpy(&pixels[6*i],font[q-symbols],5);
    }
    online = Page(2*row,pixels,sizeof pixels);
    row = (row+1) & 3;
}
