#include <Arduino.h>
#include <Wire.h>
#include "HT_SSD1306Wire.h"
#include <RadioLib.h>

/* Параметры радиоканала LoRa 868 МГц */
#define RF_FREQUENCY          868.0 // МГц

/* Пины встроенного радиочипа SX1262 на плате Heltec WiFi LoRa 32 V3 */
#define LORA_NSS   8
#define LORA_DIO1  14
#define LORA_NRST  12
#define LORA_BUSY  13

/* Пины UART для связи с STM32 */
#define STM_RX_PIN 47
#define STM_TX_PIN 48

SX1262 radio = new Module(LORA_NSS, LORA_DIO1, LORA_NRST, LORA_BUSY);
SSD1306Wire factory_display(0x3c, 500000, SDA_OLED, SCL_OLED, GEOMETRY_128_64, RST_OLED);

uint32_t pkt_counter = 0;

void VextON(void) {
  pinMode(Vext, OUTPUT);
  digitalWrite(Vext, LOW);
}

void setup() {
  Serial.begin(115200);
  Serial1.begin(115200, SERIAL_8N1, STM_RX_PIN, STM_TX_PIN);

  VextON();
  delay(100);

  factory_display.init();
  factory_display.setFont(ArialMT_Plain_10);
  factory_display.clear();
  factory_display.drawString(0, 0, "LORA GATEWAY 868MHz");
  factory_display.drawString(0, 16, "INIT SX1262...");
  factory_display.display();

  /* Инициализация радиочипа SX1262 через открытую RadioLib */
  ConfigLoRa_t cfg = { 868000000 };
  int state = radio.begin(cfg);

  factory_display.clear();
  factory_display.drawString(0, 0, "LORA GATEWAY 868MHz");
  if (state == RADIOLIB_ERR_NONE) {
    factory_display.drawString(0, 16, "RADIO OK! WAIT STM32");
  } else {
    factory_display.drawString(0, 16, "RADIO ERR: " + String(state));
  }
  factory_display.display();
}

void loop() {
  /* 1. Приём строки телеметрии от STM32 по UART */
  if (Serial1.available()) {
    String line = Serial1.readStringUntil('\n');
    line.trim();
    if (line.length() > 2) { // Игнорируем случайный мусор и пустые строки
      pkt_counter++;
      Serial.println("[STM32 -> LORA] " + line);

      factory_display.clear();
      factory_display.drawString(0, 0, "LORA TX 868MHz #" + String(pkt_counter));
      factory_display.drawString(0, 18, "DATA: " + line);
      factory_display.drawString(0, 38, "SEND CH1/CH2/CH3 IN PC");
      factory_display.display();

      radio.transmit(line);
    }
  }

  /* 2. Отправка команд CH1 / CH2 / CH3 с ПК обратно в STM32 */
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial1.println(cmd);
      Serial.println("[PC -> STM32] " + cmd);
    }
  }
}
