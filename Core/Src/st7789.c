/*
 * st7789.c
 *
 *  Created on: 7 дек. 2026 г.
 *      Author: Billy
 */

#include "st7789.h"

extern SPI_HandleTypeDef hspi1;

/* Управление управляющими ножками дисплея */
#define CS_LOW()	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET)
#define CS_HIGH()	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET)
#define DC_CMD()	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET)
#define DC_DATA()	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET)
#define RES_LOW()	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define RES_HIGH()	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)

/* Буфер строки для быстрой передачи через DMA (320 пикселей * 2 байта = 640 байт) */
static uint8_t dma_line_buf[ST7789_WIDTH * 2];

static void ST7789_WriteCmd(uint8_t cmd) {
	DC_CMD();
	CS_LOW();
	HAL_SPI_Transmit(&hspi1, &cmd, 1, 10);
	CS_HIGH();
}

static void ST7789_WriteData(uint8_t *data, uint16_t size) {
	DC_DATA();
	CS_LOW();
	HAL_SPI_Transmit(&hspi1, data, size, 10);
	CS_HIGH();
}

static void ST7789_WriteByte(uint8_t data) {
	ST7789_WriteData(&data, 1);
}

static void ST7789_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
	uint8_t data[4];
	x0 += ST7789_X_OFFSET;
	x1 += ST7789_X_OFFSET;
	y0 += ST7789_Y_OFFSET;
	y1 += ST7789_Y_OFFSET;

	ST7789_WriteCmd(0x2A); // Column Address Set
	data[0] = x0 >> 8;
	data[1] = x0 & 0xFF;
	data[2] = x1 >> 8;
	data[3] = x1 & 0xFF;
	ST7789_WriteData(data, 4);

	ST7789_WriteCmd(0x2B); // Row Address Set
	data[0] = y0 >> 8;
	data[1] = y0 & 0xFF;
	data[2] = y1 >> 8;
	data[3] = y1 & 0xFF;
	ST7789_WriteData(data, 4);

	ST7789_WriteCmd(0x2C); // Memory Write
}

void ST7789_Init(void) {
	RES_LOW();
	HAL_Delay(20);
	RES_HIGH();
	HAL_Delay(120);

	ST7789_WriteCmd(0x11); // Sleep out
	HAL_Delay(120);

	ST7789_WriteCmd(0x36); // MADCTL: альбомная ориентация (320x170)
	ST7789_WriteByte(0x60);

	ST7789_WriteCmd(0x3A); // COLMOD: 16 бит на пиксель (RGB565)
	ST7789_WriteByte(0x05);

	ST7789_WriteCmd(0x21); // Display Inversion On (стандарт для IPS ST7789)
	ST7789_WriteCmd(0x13); // Normal Display Mode On
	ST7789_WriteCmd(0x29); // Display On
	HAL_Delay(20);
}

void ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
		uint16_t color) {
	if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT)
		return;
	if (x + w > ST7789_WIDTH)
		w = ST7789_WIDTH - x;
	if (y + h > ST7789_HEIGHT)
		h = ST7789_HEIGHT - y;

	ST7789_SetWindow(x, y, x + w - 1, y + h - 1);

	uint8_t hi = color >> 8;
	uint8_t lo = color & 0xFF;
	for (uint16_t i = 0; i < w; i++) {
		dma_line_buf[i * 2] = hi;
		dma_line_buf[i * 2 + 1] = lo;
	}

	DC_DATA();
	CS_LOW();
	for (uint16_t row = 0; row < h; row++) {
		HAL_SPI_Transmit_DMA(&hspi1, dma_line_buf, w * 2);
		while (HAL_SPI_GetState(&hspi1) != HAL_SPI_STATE_READY)
			;
	}
	CS_HIGH();
}

void ST7789_FillScreen(uint16_t color) {
	ST7789_FillRect(0, 0, ST7789_WIDTH, ST7789_HEIGHT, color);
}

/* Компактный шрифт 5x7 (ASCII 32..95: пробел, цифры, знаки и заглавные латинские буквы) */
static const uint8_t font5x7[][5] = { { 0x00, 0x00, 0x00, 0x00, 0x00 }, { 0x00,
		0x00, 0x5F, 0x00, 0x00 }, { 0x00, 0x07, 0x00, 0x07, 0x00 }, { 0x14,
		0x7F, 0x14, 0x7F, 0x14 }, { 0x24, 0x2A, 0x7F, 0x2A, 0x12 }, { 0x23,
		0x13, 0x08, 0x64, 0x62 }, { 0x36, 0x49, 0x55, 0x22, 0x50 }, { 0x00,
		0x05, 0x03, 0x00, 0x00 }, { 0x00, 0x1C, 0x22, 0x41, 0x00 }, { 0x00,
		0x41, 0x22, 0x1C, 0x00 }, { 0x08, 0x2A, 0x1C, 0x2A, 0x08 }, { 0x08,
		0x08, 0x3E, 0x08, 0x08 }, { 0x00, 0x50, 0x30, 0x00, 0x00 }, { 0x08,
		0x08, 0x08, 0x08, 0x08 }, { 0x00, 0x60, 0x60, 0x00, 0x00 }, { 0x20,
		0x10, 0x08, 0x04, 0x02 }, { 0x3E, 0x51, 0x49, 0x45, 0x3E }, { 0x00,
		0x42, 0x7F, 0x40, 0x00 }, { 0x42, 0x61, 0x51, 0x49, 0x46 }, { 0x21,
		0x41, 0x45, 0x4B, 0x31 }, { 0x18, 0x14, 0x12, 0x7F, 0x10 }, { 0x27,
		0x45, 0x45, 0x45, 0x39 }, { 0x3C, 0x4A, 0x49, 0x49, 0x30 }, { 0x01,
		0x71, 0x09, 0x05, 0x03 }, { 0x36, 0x49, 0x49, 0x49, 0x36 }, { 0x06,
		0x49, 0x49, 0x29, 0x1E }, { 0x00, 0x36, 0x36, 0x00, 0x00 }, { 0x00,
		0x56, 0x36, 0x00, 0x00 }, { 0x00, 0x08, 0x14, 0x22, 0x41 }, { 0x14,
		0x14, 0x14, 0x14, 0x14 }, { 0x41, 0x22, 0x14, 0x08, 0x00 }, { 0x02,
		0x01, 0x51, 0x09, 0x06 }, { 0x32, 0x49, 0x79, 0x41, 0x3E }, { 0x7E,
		0x11, 0x11, 0x11, 0x7E }, { 0x7F, 0x49, 0x49, 0x49, 0x36 }, { 0x3E,
		0x41, 0x41, 0x41, 0x22 }, { 0x7F, 0x41, 0x41, 0x22, 0x1C }, { 0x7F,
		0x49, 0x49, 0x49, 0x41 }, { 0x7F, 0x09, 0x09, 0x01, 0x01 }, { 0x3E,
		0x41, 0x41, 0x51, 0x32 }, { 0x7F, 0x08, 0x08, 0x08, 0x7F }, { 0x00,
		0x41, 0x7F, 0x41, 0x00 }, { 0x20, 0x40, 0x41, 0x3F, 0x01 }, { 0x7F,
		0x08, 0x14, 0x22, 0x41 }, { 0x7F, 0x40, 0x40, 0x40, 0x40 }, { 0x7F,
		0x02, 0x04, 0x02, 0x7F }, { 0x7F, 0x04, 0x08, 0x10, 0x7F }, { 0x3E,
		0x41, 0x41, 0x41, 0x3E }, { 0x7F, 0x09, 0x09, 0x09, 0x06 }, { 0x3E,
		0x41, 0x51, 0x21, 0x5E }, { 0x7F, 0x09, 0x19, 0x29, 0x46 }, { 0x46,
		0x49, 0x49, 0x49, 0x31 }, { 0x01, 0x01, 0x7F, 0x01, 0x01 }, { 0x3F,
		0x40, 0x40, 0x40, 0x3F }, { 0x1F, 0x20, 0x40, 0x20, 0x1F }, { 0x7F,
		0x20, 0x18, 0x20, 0x7F }, { 0x63, 0x14, 0x08, 0x14, 0x63 }, { 0x03,
		0x04, 0x78, 0x04, 0x03 }, { 0x61, 0x51, 0x49, 0x45, 0x43 }, { 0x00,
		0x00, 0x7F, 0x41, 0x41 }, { 0x02, 0x04, 0x08, 0x10, 0x20 }, { 0x41,
		0x41, 0x7F, 0x00, 0x00 }, { 0x04, 0x02, 0x01, 0x02, 0x04 }, { 0x40,
		0x40, 0x40, 0x40, 0x40 } };

void ST7789_DrawChar(uint16_t x, uint16_t y, char ch, uint16_t color,
		uint16_t bg, uint8_t scale) {
	if (ch >= 'a' && ch <= 'z')
		ch -= 32; // Автоперевод в заглавные
	if (ch < 32 || ch > 95)
		ch = '?';

	uint16_t cw = 6 * scale;
	uint16_t ch_h = 8 * scale;
	ST7789_SetWindow(x, y, x + cw - 1, y + ch_h - 1);

	static uint8_t buf[6 * 8 * 9 * 2]; // Поддержка масштаба до x2..x3 без лишней памяти
	if (scale > 3)
		scale = 3;
	uint16_t idx = 0;

	for (uint8_t row = 0; row < 8; row++) {
		for (uint8_t sy = 0; sy < scale; sy++) {
			for (uint8_t col = 0; col < 6; col++) {
				uint8_t line = (col < 5) ? font5x7[ch - 32][col] : 0x00;
				uint16_t px = (row < 7 && (line & (1 << row))) ? color : bg;
				for (uint8_t sx = 0; sx < scale; sx++) {
					buf[idx++] = px >> 8;
					buf[idx++] = px & 0xFF;
				}
			}
		}
	}
	ST7789_WriteData(buf, idx);
}

void ST7789_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t color,
		uint16_t bg, uint8_t scale) {
	while (*str) {
		if (x + 6 * scale > ST7789_WIDTH)
			break;
		ST7789_DrawChar(x, y, *str++, color, bg, scale);
		x += 6 * scale;
	}
}

void ST7789_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
	if (x >= ST7789_WIDTH || y >= ST7789_HEIGHT)
		return;
	ST7789_SetWindow(x, y, x, y);
	uint8_t data[2] = { (uint8_t) (color >> 8), (uint8_t) (color & 0xFF) };
	ST7789_WriteData(data, 2);
}

void ST7789_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,
		uint16_t color) {
	int16_t dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
	int16_t sx = (x0 < x1) ? 1 : -1;
	int16_t dy = (y1 > y0) ? -(int16_t) (y1 - y0) : -(int16_t) (y0 - y1);
	int16_t sy = (y0 < y1) ? 1 : -1;
	int16_t err = dx + dy, e2;

	for (;;) {
		ST7789_DrawPixel(x0, y0, color);
		if (x0 == x1 && y0 == y1)
			break;
		e2 = 2 * err;
		if (e2 >= dy) {
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx) {
			err += dx;
			y0 += sy;
		}
	}
}

void ST7789_DrawGraph(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
		const uint8_t *y_pts, uint16_t count, uint16_t line_color) {
	ST7789_SetWindow(x, y, x + w - 1, y + h - 1);
	DC_DATA();
	CS_LOW();

	for (uint16_t row = 0; row < h; row++) {
		/* 1. Заполняем строку фоном / рамкой / центральной сеткой */
		for (uint16_t col = 0; col < w; col++) {
			uint16_t c = COLOR_BLACK;
			if (row == 0 || row == h - 1) {
				c = COLOR_DARKGRAY;
			} else if (row == h / 2 && (col % 8 == 0)) {
				c = COLOR_DARKGRAY;
			}
			dma_line_buf[col * 2] = c >> 8;
			dma_line_buf[col * 2 + 1] = c & 0xFF;
		}

		/* 2. Накладываем пиксели кривой (с вертикальным соединением соседних точек) */
		for (uint16_t i = 0; i < count; i++) {
			uint16_t col = i * 2;
			if (col >= w)
				break;

			uint8_t y0 = y_pts[i];
			uint8_t y1 = (i + 1 < count) ? y_pts[i + 1] : y0;
			uint8_t ymin = (y0 < y1) ? y0 : y1;
			uint8_t ymax = (y0 > y1) ? y0 : y1;

			if (row >= ymin && row <= ymax) {
				dma_line_buf[col * 2] = line_color >> 8;
				dma_line_buf[col * 2 + 1] = line_color & 0xFF;
				if (col + 1 < w) {
					dma_line_buf[(col + 1) * 2] = line_color >> 8;
					dma_line_buf[(col + 1) * 2 + 1] = line_color & 0xFF;
				}
			}
		}

		/* 3. Отправляем готовую строку через DMA за один проход */
		HAL_SPI_Transmit_DMA(&hspi1, dma_line_buf, w * 2);
		while (HAL_SPI_GetState(&hspi1) != HAL_SPI_STATE_READY)
			;
	}

	CS_HIGH();
}
