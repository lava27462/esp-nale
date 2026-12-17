#pragma once
#include <Arduino.h>

enum Btn {
  BTN_NONE = 0,
  B_UP, B_DOWN, B_OK, B_LEFT, B_RIGHT
};

void buttonsInit();
Btn  buttonsRead();
bool buttonsHeld(Btn b);
bool buttonsExitCombo();
void buttonsSleepInit();
void buttonsSleepTick();
void buttonsActivityTick();

extern Btn webBtnPress;
extern bool webExitFlag;

// Включает/выключает режим комбо-отложки UP+OK.
// По умолчанию выключен — OK/UP выдаются мгновенно.
void buttonsSetComboMode(bool on);
bool buttonsGetComboMode();