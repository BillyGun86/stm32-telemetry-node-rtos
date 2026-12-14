/*
 * lora_uart.h
 *
 *  Created on: 14 дек. 2026 г.
 *      Author: Billy
 */

#ifndef INC_LORA_UART_H_
#define INC_LORA_UART_H_

#include "main.h"

void LoRaUART_Init(void);
void LoRaUART_RxCallback(void);
void LoRaUART_SendTelemetry(uint8_t ch, float val1, float val2, uint16_t raw);
uint8_t LoRaUART_ReadCommand(uint8_t *target_ch);

#endif /* INC_LORA_UART_H_ */
