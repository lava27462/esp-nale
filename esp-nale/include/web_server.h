#pragma once
#include <Arduino.h>

void webServerStart();
void webServerTick();
void webServerStop();
bool webServerIsRunning();

extern String screenJson;