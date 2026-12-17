#pragma once

#include <Arduino.h>

// Результат обработки экранной клавиатуры.
enum KeyboardResult : uint8_t {
    KEYBOARD_ACTIVE = 0,
    KEYBOARD_DONE,
    KEYBOARD_MINIMIZED,
    KEYBOARD_CANCELLED
};

// Открыть клавиатуру. Начальный текст можно передать сразу.
void keyboardOpen(const String& initialText = "");

// Вызывать в loop() того приложения, которое открыло клавиатуру.
// Функция сама обрабатывает кнопки и рисует клавиатуру.
KeyboardResult keyboardLoop();

// Управление состоянием клавиатуры.
void keyboardMinimize();
void keyboardRestore();
void keyboardClose();

bool keyboardIsOpen();
bool keyboardIsMinimized();

// Получить текущий текст. После KEYBOARD_DONE скопируй его
// в переменную своего приложения.
const String& keyboardGetText();

// Очистить введённый текст.
void keyboardClear();
