/*
 * bmp280.c
 *
 *  Created on: 5 дек. 2026 г.
 *      Author: Billy
 */

#include "bmp280.h"

extern I2C_HandleTypeDef hi2c1;

#define BMP280_ADDR_1 (0x76 << 1)
#define BMP280_ADDR_2 (0x77 << 1)

static uint8_t bmp280_addr = 0;

/* Калибровочные коэффициенты из памяти датчика */
static uint16_t dig_T1;
static int16_t dig_T2, dig_T3;
static uint16_t dig_P1;
static int16_t dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;

static uint8_t BMP280_ReadReg(uint8_t reg, uint8_t *buf, uint16_t len) {
	return (HAL_I2C_Mem_Read(&hi2c1, bmp280_addr, reg, I2C_MEMADD_SIZE_8BIT,
			buf, len, 100) == HAL_OK);
}

static uint8_t BMP280_WriteReg(uint8_t reg, uint8_t val) {
	return (HAL_I2C_Mem_Write(&hi2c1, bmp280_addr, reg, I2C_MEMADD_SIZE_8BIT,
			&val, 1, 100) == HAL_OK);
}

uint8_t BMP280_Init(void) {
	uint8_t id = 0;
	bmp280_addr = 0;

	/* Проверяем оба возможных адреса I2C */
	if (HAL_I2C_IsDeviceReady(&hi2c1, BMP280_ADDR_1, 2, 50) == HAL_OK) {
		bmp280_addr = BMP280_ADDR_1;
	} else if (HAL_I2C_IsDeviceReady(&hi2c1, BMP280_ADDR_2, 2, 50) == HAL_OK) {
		bmp280_addr = BMP280_ADDR_2;
	} else {
		return 0;
	}

	/* Читаем регистр ID (0xD0): 0x58 = BMP280, 0x60 = BME280 */
	if (!BMP280_ReadReg(0xD0, &id, 1) || (id != 0x58 && id != 0x60)) {
		bmp280_addr = 0;
		return 0;
	}

	/* Читаем 24 байта заводских калибровок (0x88..0x9F) */
	uint8_t cal[24];
	if (!BMP280_ReadReg(0x88, cal, 24))
		return 0;

	dig_T1 = (cal[1] << 8) | cal[0];
	dig_T2 = (cal[3] << 8) | cal[2];
	dig_T3 = (cal[5] << 8) | cal[4];
	dig_P1 = (cal[7] << 8) | cal[6];
	dig_P2 = (cal[9] << 8) | cal[8];
	dig_P3 = (cal[11] << 8) | cal[10];
	dig_P4 = (cal[13] << 8) | cal[12];
	dig_P5 = (cal[15] << 8) | cal[14];
	dig_P6 = (cal[17] << 8) | cal[16];
	dig_P7 = (cal[19] << 8) | cal[18];
	dig_P8 = (cal[21] << 8) | cal[20];
	dig_P9 = (cal[23] << 8) | cal[22];

	/* Включаем нормальный режим работы: osrs_t x1, osrs_p x1, Normal mode */
	if (!BMP280_WriteReg(0xF4, 0x27))
		return 0;

	return 1;
}

uint8_t BMP280_ReadData(float *temperature, float *pressure_mmhg) {
	if (bmp280_addr == 0) {
		if (!BMP280_Init())
			return 0;
	}

	uint8_t data[6];
	if (!BMP280_ReadReg(0xF7, data, 6)) {
		bmp280_addr = 0;
		return 0;
	}

	/*Сырые 20-битные данные АЦП датчика имеют температурный дрейф,
	 * поэтому при инициализации мы вычитываем 24 байта заводских
	 * калибровочных коэффициентов из регистров 0x88..0x9F
	 * и прогоняем сырые значения через целочисленный алгоритм
	 * компенсации из даташита Bosch*/

	/* Компенсация температуры по даташиту Bosch */
	int32_t adc_P = ((int32_t) data[0] << 12) | ((int32_t) data[1] << 4)
			| (data[2] >> 4);
	int32_t adc_T = ((int32_t) data[3] << 12) | ((int32_t) data[4] << 4)
			| (data[5] >> 4);

	int32_t var1 = ((((adc_T >> 3) - ((int32_t) dig_T1 << 1)))
			* ((int32_t) dig_T2)) >> 11;
	int32_t var2 = (((((adc_T >> 4) - ((int32_t) dig_T1))
			* ((adc_T >> 4) - ((int32_t) dig_T1))) >> 12) * ((int32_t) dig_T3))
			>> 14;
	int32_t t_fine = var1 + var2;
	*temperature = ((t_fine * 5 + 128) >> 8) / 100.0f;

	/* Компенсация давления по даташиту Bosch */
	int64_t p_var1 = ((int64_t) t_fine) - 128000;
	int64_t p_var2 = p_var1 * p_var1 * (int64_t) dig_P6;
	p_var2 = p_var2 + ((p_var1 * (int64_t) dig_P5) << 17);
	p_var2 = p_var2 + (((int64_t) dig_P4) << 35);
	p_var1 = ((p_var1 * p_var1 * (int64_t) dig_P3) >> 8)
			+ ((p_var1 * (int64_t) dig_P2) << 12);
	p_var1 = (((((int64_t) 1) << 47) + p_var1)) * ((int64_t) dig_P1) >> 33;

	if (p_var1 == 0)
		return 0;

	int64_t p = 1048576 - adc_P;
	p = (((p << 31) - p_var2) * 3125) / p_var1;
	p_var1 = (((int64_t) dig_P9) * (p >> 13) * (p >> 13)) >> 25;
	p_var2 = (((int64_t) dig_P8) * p) >> 19;
	p = ((p + p_var1 + p_var2) >> 8) + (((int64_t) dig_P7) << 4);

	float pressure_pa = (float) p / 256.0f;
	*pressure_mmhg = pressure_pa * 0.00750062f;

	return 1;
}
