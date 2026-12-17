
#pragma once

#include <Arduino.h>

void tilkayoStart();
void tilkayoLoop();
void tilkayoStop();

// Начисление еды за активность в прошивке
void tilkayoOnCalculatorUse();
void tilkayoOnIrTransmit();

// Проверка, создан ли питомец
bool tilkayoIsCreated();

void tilkayoOnCalcSuccess();
void tilkayoOnIRSuccess();