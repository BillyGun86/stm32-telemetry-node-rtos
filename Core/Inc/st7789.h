/*
 * st7789.h
 *
 *  Created on: 7 дек. 2026 г.
 *      Author: Billy
 */

#ifndef INC_ST7789_H_
#define INC_ST7789_H_

#include "main.h"
#include <stdint.h>

/* Альбомная ориентация для 1.9" IPS ST7789 (170x320 -> 320x170) */
#define ST7789_WIDTH	320
#define ST7789_HEIGHT	170

/* Смещение матрицы 170x320 в памяти котроллера 240x320: (240 - 170) / 2 = 35 */
#define ST7789_X_OFFSET	0
#define ST7789_Y_OFFSET	35

/* Палитра цветов RGB565 */
#define COLOR_BLACK		0x0000
#define COLOR_WHITE		0xFFFF
#define COLOR_RED		0xF800
#define COLOR_GREEN		0x07E0
#define COLOR_BLUE		0x001F
#define COLOR_CYAN		0x07FF
#define COLOR_YELLOW	0xFFE0
#define COLOR_ORANGE	0xFD20
#define COLOR_DARKGRAY	0x2104
#define COLOR_NAVY		0x000F

void ST7789_Init(void);
void ST7789_FillScreen(uint16_t color);
void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
		uint16_t color);
void ST7789_DrawChar(uint16_t x, uint16_t y, char ch, uint16_t color,
		uint16_t bg, uint8_t scale);
void ST7789_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t color,
		uint16_t bg, uint8_t scale);

void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
		uint16_t color);

void ST7789_DrawGraph(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
		const uint8_t *y_pts, uint16_t count, uint16_t line_color);

#endif /* INC_ST7789_H_ */
