/*
 * ui.color.h
 *
 *  Created on: 7 дек. 2026 г.
 *      Author: Billy
 */

#ifndef INC_UI_COLOR_H_
#define INC_UI_COLOR_H_

#include <stdint.h>

void UIColor_Init(void);
void UIColor_ShowPotentiometer(float voltage, uint16_t raw);
void UIColor_ShowBMP280(float temp, float press_mmhg, uint8_t is_ok);
void UIColor_ShowDS18B20(float temp, uint8_t is_ok);

#endif /* INC_UI_COLOR_H_ */
