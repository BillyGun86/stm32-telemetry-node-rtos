/*
 * ds18b20.h
 *
 *  Created on: 30 нояб. 2026 г.
 *      Author: Billy
 */

#ifndef INC_DS18B20_H_
#define INC_DS18B20_H_

#include "main.h"

uint8_t DS18B20_StartConversion(void);
float   DS18B20_ReadResult(void);

#endif /* INC_DS18B20_H_ */
