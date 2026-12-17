
#include <Arduino.h>
#include <U8g2lib.h>
#include <string.h>

#include "buttons.h"
#include "keyboardNumbers.h"

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// ==========================================
// NUMERIC KEYBOARD
// ==========================================

static const char keys[4][3] = {
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
    {'.', '0', '#'}
};

static uint8_t cursorX = 0;
static uint8_t cursorY = 0;

static bool opened = false;
static String input = "";

// ==========================================
// DRAW
// ==========================================

static void drawKeyboardNumbers() {
    u8g2.clearBuffer();

    // Поле ввода
    u8g2.drawFrame(1, 1, 126, 14);
    u8g2.setFont(u8g2_font_6x10_tf);

    String shown = input;

    while (u8g2.getStrWidth(shown.c_str()) > 118 && shown.length() > 0) {
        shown.remove(0, 1);
    }

    u8g2.drawStr(4, 11, shown.c_str());

    // Цифровая клавиатура
    for (uint8_t y = 0; y < 4; y++) {
        for (uint8_t x = 0; x < 3; x++) {
            int px = 20 + x * 30;
            int py = 17 + y * 9;

            bool selected = (x == cursorX && y == cursorY);

            if (selected) {
                u8g2.drawBox(px, py, 26, 8);
                u8g2.setDrawColor(0);
            } else {
                u8g2.drawFrame(px, py, 26, 8);
                u8g2.setDrawColor(1);
            }

            if (keys[y][x] == '#') {
                u8g2.setFont(u8g2_font_5x7_tf);
                u8g2.drawStr(px + 4, py + 6, "DEL");
            } else {
                u8g2.setFont(u8g2_font_6x10_tf);

                char label[2] = {keys[y][x], '\0'};

                u8g2.drawStr(px + 10, py + 7, label);
            }

            u8g2.setDrawColor(1);
        }
    }

    // ======================================
    // КНОПКА OK — ВИДИМАЯ И НОРМАЛЬНАЯ
    // ======================================

    bool okSelected = (cursorY == 4);

    if (okSelected) {
        u8g2.drawBox(20, 54, 86, 10);
        u8g2.setDrawColor(0);
    } else {
        u8g2.drawFrame(20, 54, 86, 10);
        u8g2.setDrawColor(1);
    }

    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(56, 63, "OK");

    u8g2.setDrawColor(1);

    u8g2.sendBuffer();
}

// ==========================================
// OPEN
// ==========================================

void keyboardNumbersOpen(const String& initialText) {
    input = initialText;

    cursorX = 0;
    cursorY = 0;

    opened = true;

    drawKeyboardNumbers();
}

// ==========================================
// LOOP
// ==========================================

KeyboardNumbersResult keyboardNumbersLoop() {
    if (!opened) {
        return KEYNUM_CANCELLED;
    }

    // Выход по комбинации UP + OK
    if (buttonsExitCombo()) {
        opened = false;
        return KEYNUM_CANCELLED;
    }

    Btn b = buttonsRead();

    if (b == BTN_NONE) {
        return KEYNUM_ACTIVE;
    }

    // ======================================
    // NAVIGATION
    // ======================================

    if (b == B_LEFT) {
        if (cursorY == 4) {
            cursorY = 3;
            cursorX = 0;
        } else if (cursorX > 0) {
            cursorX--;
        }
    }

    else if (b == B_RIGHT) {
        if (cursorY == 4) {
            cursorY = 3;
            cursorX = 2;
        } else if (cursorX < 2) {
            cursorX++;
        }
    }

    else if (b == B_UP) {
        if (cursorY == 4) {
            cursorY = 3;
            cursorX = 1;
        } else if (cursorY > 0) {
            cursorY--;
        }
    }

    else if (b == B_DOWN) {
        if (cursorY < 3) {
            cursorY++;
        } else {
            cursorY = 4;
        }
    }

    // ======================================
    // SELECT
    // ======================================

    else if (b == B_OK) {
        if (cursorY == 4) {
            opened = false;
            return KEYNUM_DONE;
        }

        char key = keys[cursorY][cursorX];

        // DEL
        if (key == '#') {
            if (input.length() > 0) {
                input.remove(input.length() - 1);
            }
        }

        // Цифра или точка
        else {
            if (input.length() < 20) {
                input += key;
            }
        }
    }

    drawKeyboardNumbers();

    return KEYNUM_ACTIVE;
}

// ==========================================
// GET TEXT
// ==========================================

String keyboardNumbersGetText() {
    return input;
}

// ==========================================
// CLOSE
// ==========================================

void keyboardNumbersClose() {
    opened = false;
    input = "";

    cursorX = 0;
    cursorY = 0;
}
