/*
 * ds18b20.c
 *
 *  Created on: 30 нояб. 2026 г.
 *      Author: Billy
 */
#include "ds18b20.h"

/* Управление линией 1-Wire (PA1, режим Open-Drain) напрямую через атомарный регистр BSRR */
#define ONEWIRE_LOW()   (GPIOA->BSRR = GPIO_BSRR_BR1)   // Прижать линию PA1 к GND (0 В)
#define ONEWIRE_HIGH()  (GPIOA->BSRR = GPIO_BSRR_BS1)   // Отпустить линию PA1 (подтяжка к 3.3 В)
#define ONEWIRE_READ()  ((GPIOA->IDR & GPIO_IDR_IDR1) != 0U) // Прочитать уровень на PA1 (0 или 1)

/* Микросекундная задержка напрямую через счётчик таймера TIM2 (1 тик = 1 мкс) */
static void delay_us(uint16_t us) {
	TIM2->CNT = 0U;
	while (TIM2->CNT < us) {
		__NOP();
	}
}

/* Сигнал сброса (Reset) и проверка импульса присутствия (Presence) от датчика */
static uint8_t DS18B20_Reset(void) {
	uint8_t presence = 0;

	ONEWIRE_LOW();
	delay_us(480);          // Удерживаем шину в нуле 480 мкс

	ONEWIRE_HIGH();
	delay_us(70);    // Ждём 70 мкс, пока датчик ответит прижатием линии к земле

	if (!ONEWIRE_READ()) {
		presence = 1;       // Датчик ответил (Presence pulse detected)
	}

	delay_us(410);          // Завершаем 480-мкс слот ожидания
	return presence;
}

/* Запись одного бита в шину 1-Wire */
static void DS18B20_WriteBit(uint8_t bit) {
	if (bit) {
		ONEWIRE_LOW();
		delay_us(6);        // Короткий импульс 6 мкс для передачи '1'
		ONEWIRE_HIGH();
		delay_us(64);
	} else {
		ONEWIRE_LOW();
		delay_us(60);       // Длинный импульс 60 мкс для передачи '0'
		ONEWIRE_HIGH();
		delay_us(10);
	}
}

/* Чтение одного бита из шины 1-Wire */
static uint8_t DS18B20_ReadBit(void) {
	uint8_t bit = 0;

	ONEWIRE_LOW();
	delay_us(3);            // Инициируем тайм-слот чтения (короткий спад 3 мкс)
	ONEWIRE_HIGH();
	delay_us(10);           // Ждём стабилизации уровня от датчика

	if (ONEWIRE_READ()) {
		bit = 1;
	}

	delay_us(50);           // Выдерживаем остаток 60-мкс слота
	return bit;
}

static void DS18B20_WriteByte(uint8_t data) {
	for (uint8_t i = 0; i < 8; i++) {
		DS18B20_WriteBit(data & 0x01U);
		data >>= 1;
	}
}

static uint8_t DS18B20_ReadByte(void) {
	uint8_t value = 0;
	for (uint8_t i = 0; i < 8; i++) {
		value >>= 1;
		if (DS18B20_ReadBit()) {
			value |= 0x80U;
		}
	}
	return value;
}

uint8_t DS18B20_StartConversion(void) {
	if (!DS18B20_Reset()) {
		return 0;
	}
	DS18B20_WriteByte(0xCC); // Skip ROM (обращаемся к единственному датчику на линии)
	DS18B20_WriteByte(0x44); // Convert T (запуск измерения температуры)
	return 1;
}

float DS18B20_ReadResult(void) {
	if (!DS18B20_Reset()) {
		return -999.0f;
	}
	DS18B20_WriteByte(0xCC); // Skip ROM
	DS18B20_WriteByte(0xBE); // Read Scratchpad (чтение памяти датчика)

	uint8_t temp_lsb = DS18B20_ReadByte();
	uint8_t temp_msb = DS18B20_ReadByte();

	int16_t raw_temp = (int16_t) ((temp_msb << 8) | temp_lsb);
	return (float) raw_temp / 16.0f;
}
