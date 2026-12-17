#pragma once
#include <Arduino.h>
#include <U8g2lib.h>

enum App {
    APP_NONE,
    APP_CALC,
    APP_AUDIO,
    APP_SD,
    APP_WEBUI,
    APP_TX,
    APP_GAMES,
    APP_INFO,
    APP_AI,
    APP_TILKAYO
};

void menuInit();
void menuTick();
bool menuInApp();
void menuDrawBoot();
void menuForceExit();
void drawNoSDMessage();
void drawSDConnected();

void drawMyString(U8G2 &display, int x, int y, const char* text, uint8_t color = 1, bool bg = false);
void drawMyString(U8G2 &display, int x, int y, const String& text, uint8_t color = 1, bool bg = false);

extern bool inApp;
extern App  currentApp;
extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
const uint8_t* menuGetFrameBuffer();