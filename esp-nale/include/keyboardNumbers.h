
#pragma once

#include <Arduino.h>

enum KeyboardNumbersResult : uint8_t {
    KEYNUM_ACTIVE,
    KEYNUM_DONE,
    KEYNUM_CANCELLED
};

void keyboardNumbersOpen(const String& initialText = "");
KeyboardNumbersResult keyboardNumbersLoop();
String keyboardNumbersGetText();
void keyboardNumbersClose();
