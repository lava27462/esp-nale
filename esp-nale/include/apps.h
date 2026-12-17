
#pragma once
#include <Arduino.h>
#include "menu.h"

void appStart(App a);
void appLoop(App a);
void appStop(App a);

// Работа с сохранёнными настройками
void settingsLoad();
void settingsSave();
void settingsReset();
void settingsSetWifi(bool enabled);
