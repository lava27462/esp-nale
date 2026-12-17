#pragma once

#include <Arduino.h>

// ==========================================
// ТЕМЫ ЭКРАНА
// ==========================================

enum ScreenTheme : uint8_t {
    THEME_BLACK = 0,
    THEME_LIGHT = 1
};

// ==========================================
// ПЕРЕМЕННЫЕ НАСТРОЕК
// ==========================================

extern uint8_t screenSleepSeconds;
extern ScreenTheme screenTheme;
extern bool wifiEnabled;

// ==========================================
// УПРАВЛЕНИЕ НАСТРОЙКАМИ
// ==========================================

void settingsLoad();
void settingsSave();
void settingsReset();

void settingsSetWifi(bool enabled);
void settingsApplyWifi();

void settingsStart();
void settingsLoop();
void settingsStop();