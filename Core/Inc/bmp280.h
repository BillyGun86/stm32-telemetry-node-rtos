/*
 * bmp280.h
 *
 *  Created on: 5 дек. 2026 г.
 *      Author: Billy
 */

#ifndef INC_BMP280_H_
#define INC_BMP280_H_

#include "main.h"

uint8_t BMP280_Init(void);
uint8_t BMP280_ReadData(float *temperature, float *pressure_mmhg);

#endif /* INC_BMP280_H_ */
