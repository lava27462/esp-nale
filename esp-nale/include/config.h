#pragma once

// ---- OLED (SCL=8, SDA=9) ----
#define OLED_SDA 9
#define OLED_SCL 8
#define OLED_ADDR 0x3C

// ---- Кнопки ----
#define BTN_UP    2
#define BTN_DOWN  1
#define BTN_OK    4
#define BTN_LEFT  6
#define BTN_RIGHT 5

// ---- Динамик ----
#define MIC_PIN 4

// ---- SD (SPI) ----
#define SD_CS    7
#define SD_SCK   3
#define SD_MOSI  10
#define SD_MISO  20

// ---- ИК-передатчик ----
#define IR_TX_PIN 21

// ---- WEB UI ----
#define WIFI_SSID "ESP-NALE"
#define WIFI_PASS "espnale15"
#define WEB_USER  "nale"
#define WEB_PASS  "admin"