#include "ui_color.h"
#include "st7789.h"
#include <stdio.h>

extern volatile uint8_t g_sd_ok;

static uint8_t last_screen_id = 0;

/* Кольцевой буфер на 140 точек для живого графика (ширина 280 px по 2 px на точку) */
#define PLOT_POINTS  140
#define PLOT_X       20
#define PLOT_Y       78
#define PLOT_W       280
#define PLOT_H       60

static float plot_buf[PLOT_POINTS];
static uint16_t plot_count = 0;
static uint16_t plot_head = 0;

static void Plot_Reset(void) {
	plot_count = 0;
	plot_head = 0;
}

static void Plot_AddAndDraw(float val, float fixed_min, float fixed_max,
		uint8_t auto_scale, uint16_t line_color) {
	/* 1. Кладём новую точку в кольцевой буфер */
	plot_buf[plot_head] = val;
	plot_head = (plot_head + 1) % PLOT_POINTS;
	if (plot_count < PLOT_POINTS) {
		plot_count++;
	}

	/* 2. Вычисляем Y-координаты для всех видимых точек заранее в массив */
	uint8_t y_pts[PLOT_POINTS];
	float vmin = fixed_min;
	float vmax = fixed_max;
	uint16_t start_idx = (plot_count < PLOT_POINTS) ? 0 : plot_head;

	if (auto_scale && plot_count > 0) {
		vmin = plot_buf[start_idx];
		vmax = vmin;
		for (uint16_t i = 1; i < plot_count; i++) {
			float v = plot_buf[(start_idx + i) % PLOT_POINTS];
			if (v < vmin)
				vmin = v;
			if (v > vmax)
				vmax = v;
		}
		float span = vmax - vmin;
		if (span < 0.2f)
			span = 0.2f;
		vmin -= span * 0.15f;
		vmax += span * 0.15f;
	}

	for (uint16_t i = 0; i < plot_count; i++) {
		float v = plot_buf[(start_idx + i) % PLOT_POINTS];
		float norm = (v - vmin) / (vmax - vmin);
		if (norm < 0.0f)
			norm = 0.0f;
		if (norm > 1.0f)
			norm = 1.0f;
		y_pts[i] = (uint8_t) ((PLOT_H - 3) - (uint16_t) (norm * (PLOT_H - 6)));
	}

	/* 3. Рисуем весь график построчно через DMA за один проход без моргания */
	ST7789_DrawGraph(PLOT_X, PLOT_Y, PLOT_W, PLOT_H, y_pts, plot_count,
			line_color);
}

static void DrawHeader(const char *title, uint16_t badge_color,
		const char *badge_text) {
	ST7789_FillScreen(COLOR_BLACK);
	ST7789_FillRect(0, 0, ST7789_WIDTH, 34, badge_color);
	ST7789_DrawString(10, 9, title, COLOR_BLACK, badge_color, 2);
	ST7789_DrawString(255, 9, badge_text, COLOR_BLACK, badge_color, 2);

	if (g_sd_ok) {
		ST7789_DrawString(218, 9, "SD", COLOR_WHITE, badge_color, 2);
	}

	ST7789_FillRect(0, 146, ST7789_WIDTH, 24, COLOR_DARKGRAY);
	ST7789_DrawString(10, 151, "[1] ADC   [2] BMP280   [3] DS18B20",
	COLOR_WHITE, COLOR_DARKGRAY, 1);
}

void UIColor_Init(void) {
	ST7789_Init();
	ST7789_FillScreen(COLOR_BLACK);
	ST7789_FillRect(0, 0, ST7789_WIDTH, 34, COLOR_CYAN);
	ST7789_DrawString(12, 9, "TELEMETRY NODE RTOS", COLOR_BLACK, COLOR_CYAN, 2);

	ST7789_DrawString(20, 58, "SYSTEM READY", COLOR_GREEN, COLOR_BLACK, 3);
	ST7789_DrawString(20, 102, "PRESS BUTTON 1, 2 OR 3", COLOR_YELLOW,
	COLOR_BLACK, 2);

	ST7789_FillRect(0, 146, ST7789_WIDTH, 24, COLOR_DARKGRAY);
	ST7789_DrawString(10, 151, "[1] ADC   [2] BMP280   [3] DS18B20",
	COLOR_WHITE, COLOR_DARKGRAY, 1);
}

void UIColor_ShowPotentiometer(float voltage, uint16_t raw) {
	char buf[32];
	if (last_screen_id != 1) {
		DrawHeader("ANALOG INPUT", COLOR_CYAN, "CH 1");
		Plot_Reset();
		last_screen_id = 1;
	}

	snprintf(buf, sizeof(buf), "%.2f V   ", voltage);
	ST7789_DrawString(20, 44, buf, COLOR_WHITE, COLOR_BLACK, 3);

	snprintf(buf, sizeof(buf), "RAW:%4u", raw);
	ST7789_DrawString(195, 50, buf, COLOR_CYAN, COLOR_BLACK, 2);

	/* Живой зелёный график напряжения в диапазоне 0.00 .. 3.30 В */
	Plot_AddAndDraw(voltage, 0.0f, 3.3f, 0, COLOR_GREEN);
}

void UIColor_ShowBMP280(float temp, float press_mmhg, uint8_t is_ok) {
	char buf[32];
	if (!is_ok) {
		if (last_screen_id != 20) {
			DrawHeader("BAROMETER BMP280", COLOR_RED, "ERR");
			last_screen_id = 20;
		}
		ST7789_DrawString(20, 75, "SENSOR NOT FOUND!", COLOR_RED, COLOR_BLACK,
				2);
		return;
	}

	if (last_screen_id != 2) {
		DrawHeader("BAROMETER BMP280", COLOR_GREEN, "CH 2");
		Plot_Reset();
		last_screen_id = 2;
	}

	snprintf(buf, sizeof(buf), "T:%.1fC ", temp);
	ST7789_DrawString(20, 46, buf, COLOR_YELLOW, COLOR_BLACK, 2);

	snprintf(buf, sizeof(buf), "P:%.1fMM", press_mmhg);
	ST7789_DrawString(165, 46, buf, COLOR_WHITE, COLOR_BLACK, 2);

	/* Живой жёлтый тренд температуры с авто-масштабированием */
	Plot_AddAndDraw(temp, 0.0f, 0.0f, 1, COLOR_YELLOW);
}

void UIColor_ShowDS18B20(float temp, uint8_t is_ok) {
	char buf[32];
	if (!is_ok) {
		if (last_screen_id != 30) {
			DrawHeader("1-WIRE DS18B20", COLOR_RED, "ERR");
			last_screen_id = 30;
		}
		ST7789_DrawString(20, 75, "NO SENSOR ON PA1!", COLOR_RED, COLOR_BLACK,
				2);
		return;
	}

	if (last_screen_id != 3) {
		DrawHeader("1-WIRE DS18B20", COLOR_ORANGE, "CH 3");
		Plot_Reset();
		last_screen_id = 3;
	}

	uint16_t t_color = (temp > 30.0f) ? COLOR_RED : COLOR_CYAN;
	snprintf(buf, sizeof(buf), "%.2f C   ", temp);
	ST7789_DrawString(20, 44, buf, t_color, COLOR_BLACK, 3);

	/* Живой тренд температуры 1-Wire с авто-масштабированием */
	Plot_AddAndDraw(temp, 0.0f, 0.0f, 1, t_color);
}
