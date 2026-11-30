#include "ssd1306.h"
#include "main.h"
extern I2C_HandleTypeDef hi2c1;

#include <string.h>

static uint8_t SSD1306_Buffer[SSD1306_WIDTH * SSD1306_HEIGHT / 8];
static uint16_t CurrentX = 0;
static uint16_t CurrentY = 0;

static void SSD1306_WriteCommand(uint8_t command)
{
    uint8_t data[2] = {0x00, command};
    HAL_I2C_Master_Transmit(&hi2c1, SSD1306_I2C_ADDR,
                            data, 2, HAL_MAX_DELAY);
}

static void SSD1306_WriteData(uint8_t *data, uint16_t size)
{
    uint8_t packet[129];

    while (size > 0) {
        uint16_t amount = (size > 128) ? 128 : size;
        packet[0] = 0x40;
        memcpy(&packet[1], data, amount);

        HAL_I2C_Master_Transmit(&hi2c1, SSD1306_I2C_ADDR,
                                packet, amount + 1, HAL_MAX_DELAY);

        data += amount;
        size -= amount;
    }
}

void SSD1306_Init(void)
{
    HAL_Delay(100);

    SSD1306_WriteCommand(0xAE);
    SSD1306_WriteCommand(0x20);
    SSD1306_WriteCommand(0x02);
    SSD1306_WriteCommand(0xB0);
    SSD1306_WriteCommand(0xC8);
    SSD1306_WriteCommand(0x00);
    SSD1306_WriteCommand(0x10);
    SSD1306_WriteCommand(0x40);
    SSD1306_WriteCommand(0x81);
    SSD1306_WriteCommand(0x7F);
    SSD1306_WriteCommand(0xA1);
    SSD1306_WriteCommand(0xA6);
    SSD1306_WriteCommand(0xA8);
    SSD1306_WriteCommand(0x3F);
    SSD1306_WriteCommand(0xA4);
    SSD1306_WriteCommand(0xD3);
    SSD1306_WriteCommand(0x00);
    SSD1306_WriteCommand(0xD5);
    SSD1306_WriteCommand(0x80);
    SSD1306_WriteCommand(0xD9);
    SSD1306_WriteCommand(0xF1);
    SSD1306_WriteCommand(0xDA);
    SSD1306_WriteCommand(0x12);
    SSD1306_WriteCommand(0xDB);
    SSD1306_WriteCommand(0x40);
    SSD1306_WriteCommand(0x8D);
    SSD1306_WriteCommand(0x14);
    SSD1306_WriteCommand(0xAF);

    SSD1306_Clear();
    SSD1306_UpdateScreen();
}

void SSD1306_UpdateScreen(void)
{
    for (uint8_t page = 0; page < 8; page++) {
        SSD1306_WriteCommand(0xB0 + page);
        SSD1306_WriteCommand(0x00);
        SSD1306_WriteCommand(0x10);
        SSD1306_WriteData(&SSD1306_Buffer[SSD1306_WIDTH * page],
                          SSD1306_WIDTH);
    }
}

void SSD1306_Fill(SSD1306_COLOR color)
{
    memset(SSD1306_Buffer, color == White ? 0xFF : 0x00,
           sizeof(SSD1306_Buffer));
}

void SSD1306_Clear(void)
{
    SSD1306_Fill(Black);
    CurrentX = 0;
    CurrentY = 0;
}

void SSD1306_GotoXY(uint16_t x, uint16_t y)
{
    CurrentX = x;
    CurrentY = y;
}

static const uint8_t *Glyph(char c)
{
    static const uint8_t space[5] = {0,0,0,0,0};
    static const uint8_t digits[10][5] = {
        {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
        {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},
        {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
        {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
        {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}
    };
    static const uint8_t upper[26][5] = {
        {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},
        {0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},
        {0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},
        {0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},
        {0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},
        {0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
        {0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},
        {0x3E,0x41,0x41,0x41,0x3E},{0x7F,0x09,0x09,0x09,0x06},
        {0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},
        {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
        {0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},
        {0x7F,0x20,0x18,0x20,0x7F},{0x63,0x14,0x08,0x14,0x63},
        {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43}
    };
    static const uint8_t colon[5] = {0x00,0x36,0x36,0x00,0x00};
    static const uint8_t star[5] = {0x14,0x08,0x3E,0x08,0x14};
    static const uint8_t hash[5] = {0x14,0x7F,0x14,0x7F,0x14};

    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c >= 'a' && c <= 'z') c -= ('a' - 'A');
    if (c >= 'A' && c <= 'Z') return upper[c - 'A'];
    if (c == ':') return colon;
    if (c == '*') return star;
    if (c == '#') return hash;
    return space;
}

char SSD1306_Putc(char ch, FontDef Font, SSD1306_COLOR color)
{
    if (CurrentX + Font.FontWidth >= SSD1306_WIDTH) {
        CurrentX = 0;
        CurrentY += Font.FontHeight;
    }
    if (CurrentY + Font.FontHeight >= SSD1306_HEIGHT) return 0;

    const uint8_t *glyph = Glyph(ch);
    for (uint8_t x = 0; x < 5; x++) {
        for (uint8_t y = 0; y < 7; y++) {
            if (glyph[x] & (1 << y)) {
                uint16_t index = (CurrentX + x) +
                                 ((CurrentY + y) / 8) * SSD1306_WIDTH;
                if (color == White) SSD1306_Buffer[index] |=
                    (1 << ((CurrentY + y) % 8));
                else SSD1306_Buffer[index] &=
                    ~(1 << ((CurrentY + y) % 8));
            }
        }
    }
    CurrentX += Font.FontWidth;
    return ch;
}

char SSD1306_Puts(char *str, FontDef Font, SSD1306_COLOR color)
{
    while (*str) {
        if (SSD1306_Putc(*str, Font, color) != *str) return *str;
        str++;
    }
    return *str;
}
