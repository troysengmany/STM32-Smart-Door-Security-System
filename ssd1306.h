#ifndef SSD1306_H
#define SSD1306_H

#include "main.h"
#include "fonts.h"

#define SSD1306_WIDTH  128
#define SSD1306_HEIGHT 64
#define SSD1306_I2C_ADDR (0x3C << 1)

typedef enum {
    Black = 0x00,
    White = 0x01
} SSD1306_COLOR;

void SSD1306_Init(void);
void SSD1306_UpdateScreen(void);
void SSD1306_Fill(SSD1306_COLOR color);
void SSD1306_Clear(void);
void SSD1306_GotoXY(uint16_t x, uint16_t y);
char SSD1306_Putc(char ch, FontDef Font, SSD1306_COLOR color);
char SSD1306_Puts(char *str, FontDef Font, SSD1306_COLOR color);

#endif
