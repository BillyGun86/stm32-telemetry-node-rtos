#include "lora_uart.h"
#include <stdio.h>
#include <string.h>

extern UART_HandleTypeDef huart1;

/* Кольцевой буфер приёма (FIFO Ring Buffer) на 64 байта */
#define RX_BUF_SIZE 64
static volatile uint8_t rx_buf[RX_BUF_SIZE];
static volatile uint16_t rx_head = 0;
static volatile uint16_t rx_tail = 0;
static uint8_t rx_byte = 0;

/* Буфер сборки входящей текстовой строки */
static char cmd_line[32];
static uint8_t cmd_pos = 0;

void LoRaUART_Init(void) {
    /* Очищаем возможные флаги ошибок линии после старта питания */
    __HAL_UART_CLEAR_OREFLAG(&huart1);
    __HAL_UART_CLEAR_FEFLAG(&huart1);
    /* Запускаем приём по 1 байту в режиме прерываний */
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

/* Вызывается из прерывания при приходе каждого байта по UART */
void LoRaUART_RxCallback(void) {
    uint16_t next_head = (rx_head + 1) % RX_BUF_SIZE;
    if (next_head != rx_tail) { // Если буфер не переполнен
        rx_buf[rx_head] = rx_byte;
        rx_head = next_head;
    }
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

/* Отправка строки телеметрии в Heltec LoRa */
void LoRaUART_SendTelemetry(uint8_t ch, float val1, float val2, uint16_t raw) {
    char tx_buf[48];
    int len = snprintf(tx_buf, sizeof(tx_buf), "$CH%u,%.2f,%.1f,%u\n", ch, val1, val2, raw);
    if (len > 0) {
        HAL_UART_Transmit(&huart1, (uint8_t *)tx_buf, (uint16_t)len, 50);
    }
}

/* Чтение из кольцевого буфера и разбор входящих команд (CH1 / CH2 / CH3) */
uint8_t LoRaUART_ReadCommand(uint8_t *target_ch) {
    while (rx_tail != rx_head) {
        char c = (char)rx_buf[rx_tail];
        rx_tail = (rx_tail + 1) % RX_BUF_SIZE;

        if (c == '\n' || c == '\r') {
            if (cmd_pos > 0) {
                cmd_line[cmd_pos] = '\0';
                cmd_pos = 0;

                if (strstr(cmd_line, "CH1")) { *target_ch = 1; return 1; }
                if (strstr(cmd_line, "CH2")) { *target_ch = 2; return 1; }
                if (strstr(cmd_line, "CH3")) { *target_ch = 3; return 1; }
            }
        } else if (cmd_pos < sizeof(cmd_line) - 1) {
            cmd_line[cmd_pos++] = c;
        }
    }
    return 0;
}
