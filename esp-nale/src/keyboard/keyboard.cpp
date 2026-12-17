
#include "keyboard.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <string.h>
#include <charmap.h>

#include "buttons.h"
#include "config.h"

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// =====================================================
// СОСТОЯНИЕ
// =====================================================

static String keyboardText;

static bool keyboardOpenState = false;
static bool keyboardMinimizedState = false;

static uint8_t keyboardLanguage = 0;
static uint8_t keyboardPage = 0;

static bool keyboardShift = false;
static bool keyboardCaps = false;

static uint8_t keyCursorX = 0;
static uint8_t keyCursorY = 0;

static KeyboardResult keyboardLastResult = KEYBOARD_ACTIVE;

static const uint8_t KEY_COLS = 10;
static const uint8_t KEY_ROWS = 4;

static const uint8_t KEY_X = 3;
static const uint8_t KEY_Y = 19;
static const uint8_t KEY_W = 12;
static const uint8_t KEY_H = 10;

// =====================================================
// ENGLISH QWERTY
// =====================================================

static const char* const englishLower[3][10] = {
    {"q","w","e","r","t","y","u","i","o","p"},
    {"a","s","d","f","g","h","j","k","l","."},
    {"z","x","c","v","b","n","m",",","?","!"}
};

static const char* const englishUpper[3][10] = {
    {"Q","W","E","R","T","Y","U","I","O","P"},
    {"A","S","D","F","G","H","J","K","L","."},
    {"Z","X","C","V","B","N","M",",","?","!"}
};

// =====================================================
// РУССКАЯ ЙЦУКЕН
// =====================================================

static const char* const russianLower[3][10] = {
    {
        "\xD0\xB9", "\xD1\x86", "\xD1\x83", "\xD0\xBA", "\xD0\xB5",
        "\xD0\xBD", "\xD0\xB3", "\xD1\x88", "\xD1\x89", "\xD0\xB7"
    },
    {
        "\xD1\x84", "\xD1\x8B", "\xD0\xB2", "\xD0\xB0", "\xD0\xBF",
        "\xD1\x80", "\xD0\xBE", "\xD0\xBB", "\xD0\xB4", "\xD0\xB6"
    },
    {
        "\xD1\x8F", "\xD1\x87", "\xD1\x81", "\xD0\xBC", "\xD0\xB8",
        "\xD1\x82", "\xD1\x8C", "\xD0\xB1", "\xD1\x8E", "\xD1\x91"
    }
};

static const char* const russianUpper[3][10] = {
    {
        "\xD0\x99", "\xD0\xA6", "\xD0\xA3", "\xD0\x9A", "\xD0\x95",
        "\xD0\x9D", "\xD0\x93", "\xD0\xA8", "\xD0\xA9", "\xD0\x97"
    },
    {
        "\xD0\xA4", "\xD0\xAB", "\xD0\x92", "\xD0\x90", "\xD0\x9F",
        "\xD0\xA0", "\xD0\x9E", "\xD0\x9B", "\xD0\x94", "\xD0\x96"
    },
    {
        "\xD0\xAF", "\xD0\xA7", "\xD0\xA1", "\xD0\x9C", "\xD0\x98",
        "\xD0\xA2", "\xD0\xAC", "\xD0\x91", "\xD0\xAE", "\xD0\x81"
    }
};

// =====================================================
// СИМВОЛЫ
// =====================================================

static const char* const symbolKeys[3][10] = {
    {"1","2","3","4","5","6","7","8","9","0"},
    {"@","#","$","%","^","&","*","(",")","_"},
    {"-","+","=","/","\\","[","]","{","}","?"}
};

static const char* const symbolKeysAlt[3][10] = {
    {"!","`","~",":",";","'","\"","<",">","|"},
    {"€","£","¥","©","®","°","±","×","÷","+"},
    {".",",","?","!","@","#","$","%","&","*"}
};

// =====================================================
// UTF-8
// =====================================================

static uint8_t utf8CharBytes(uint8_t c) {
    if ((c & 0x80) == 0) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

static uint16_t utf8Count(const String& value) {
    uint16_t count = 0;

    for (uint16_t i = 0; i < value.length();) {
        uint8_t len = utf8CharBytes((uint8_t)value[i]);

        if (i + len > value.length()) {
            len = 1;
        }

        i += len;
        count++;
    }

    return count;
}

static void eraseLastUtf8() {
    if (keyboardText.length() == 0) return;

    int pos = keyboardText.length() - 1;

    while (pos > 0 &&
           (((uint8_t)keyboardText[pos] & 0xC0) == 0x80)) {
        pos--;
    }

    keyboardText.remove(pos);
}

// =====================================================
// ОТРИСОВКА CHARMAP
// =====================================================

static void drawKeyboardText(
    int x,
    int y,
    const char* text,
    uint8_t color
) {
    if (!text) return;

    int cursorX = x;

    for (int i = 0; text[i];) {
        uint8_t len = utf8CharBytes((uint8_t)text[i]);

        if (len > 3) len = 1;

        uint8_t available = 0;

        while (available < len && text[i + available]) {
            available++;
        }

        if (available == 0) break;
        if (available != len) len = available;

        char symbol[4] = {0};

        for (uint8_t j = 0; j < len; j++) {
            symbol[j] = text[i + j];
        }

        bool found = false;

        for (size_t g = 0; g < sizeof(font) / sizeof(font[0]); g++) {
            if (strcmp(font[g].utf8_char, symbol) == 0) {
                u8g2.setDrawColor(color);

                for (uint8_t col = 0; col < 5; col++) {
                    uint8_t column = font[g].data[col];

                    for (uint8_t row = 0; row < 7; row++) {
                        if (column & (1 << row)) {
                            u8g2.drawPixel(
                                cursorX + col,
                                y - 7 + row
                            );
                        }
                    }
                }

                found = true;
                break;
            }
        }

        if (!found) {
            u8g2.setDrawColor(color);
            u8g2.drawFrame(cursorX, y - 6, 5, 6);
        }

        cursorX += 6;
        i += len;
    }

    u8g2.setDrawColor(1);
}

// =====================================================
// ПОЛУЧЕНИЕ СИМВОЛА
// =====================================================

static const char* getCharacterKey(uint8_t row, uint8_t col) {
    if (row >= 3 || col >= KEY_COLS) return "";

    if (keyboardPage == 1) {
        return keyboardShift
            ? symbolKeysAlt[row][col]
            : symbolKeys[row][col];
    }

    bool upper = keyboardShift || keyboardCaps;

    if (keyboardLanguage == 1) {
        return upper
            ? englishUpper[row][col]
            : englishLower[row][col];
    }

    return upper
        ? russianUpper[row][col]
        : russianLower[row][col];
}

// =====================================================
// ЦЕНТРИРОВАНИЕ
// =====================================================

static int getLabelWidth(const char* label) {
    if (!label) return 0;

    return utf8Count(String(label)) * 6;
}

static void drawCenteredLabel(
    int x,
    int y,
    int width,
    const char* label,
    uint8_t color
) {
    int textWidth = getLabelWidth(label);
    int textX = x + (width - textWidth) / 2;

    if (textX < x + 1) {
        textX = x + 1;
    }

    drawKeyboardText(textX, y, label, color);
}

// =====================================================
// ПОЛЕ ВВОДА
// =====================================================

static void drawInputField() {
    String shown = keyboardText;

    while (utf8Count(shown) > 17) {
        uint8_t len = utf8CharBytes((uint8_t)shown[0]);

        if (len > shown.length()) len = 1;

        shown.remove(0, len);
    }

    u8g2.setDrawColor(1);
    u8g2.drawFrame(1, 1, 126, 9);

    drawKeyboardText(3, 8, shown.c_str(), 1);
}

// =====================================================
// СТАТУС
// =====================================================

static void drawKeyboardStatus() {
    if (keyboardPage == 1) {
        drawKeyboardText(2, 17, "123", 1);
    } else {
        drawKeyboardText(
            2,
            17,
            keyboardLanguage == 0 ? "RUS" : "ENG",
            1
        );
    }

    if (keyboardCaps) {
        drawKeyboardText(35, 17, "CAPS", 1);
    } else if (keyboardShift) {
        drawKeyboardText(35, 17, "SHIFT", 1);
    }
}

// =====================================================
// ОБЫЧНАЯ КЛАВИША
// РАМКИ У НЕВЫБРАННЫХ КЛАВИШ УБРАНЫ
// =====================================================

static void drawKeyboardKey(
    uint8_t x,
    uint8_t y,
    const char* label,
    bool selected
) {
    int px = KEY_X + x * KEY_W;
    int py = KEY_Y + y * KEY_H;

    int width = KEY_W - 1;
    int height = KEY_H - 1;

    if (selected) {
        u8g2.setDrawColor(1);
        u8g2.drawBox(px, py, width, height);

        drawCenteredLabel(
            px,
            py + 8,
            width,
            label,
            0
        );
    } else {
        drawCenteredLabel(
            px,
            py + 8,
            width,
            label,
            1
        );
    }

    u8g2.setDrawColor(1);
}

// =====================================================
// ШИРОКАЯ КЛАВИША
// РАМКИ У НЕВЫБРАННЫХ КЛАВИШ УБРАНЫ
// =====================================================

static void drawWideKey(
    uint8_t startCol,
    uint8_t cells,
    const char* label,
    bool selected
) {
    int px = KEY_X + startCol * KEY_W;
    int py = KEY_Y + 3 * KEY_H;

    int width = cells * KEY_W - 1;
    int height = KEY_H - 1;

    if (selected) {
        u8g2.setDrawColor(1);
        u8g2.drawBox(px, py, width, height);

        drawCenteredLabel(
            px,
            py + 8,
            width,
            label,
            0
        );
    } else {
        drawCenteredLabel(
            px,
            py + 8,
            width,
            label,
            1
        );
    }

    u8g2.setDrawColor(1);
}

// =====================================================
// НИЖНИЙ РЯД
// =====================================================

static void drawBottomRow() {
    drawKeyboardKey(
        0, 3, "C",
        keyCursorY == 3 && keyCursorX == 0
    );

    drawKeyboardKey(
        1, 3,
        keyboardLanguage == 0 ? "Я" : "E",
        keyCursorY == 3 && keyCursorX == 1
    );

    drawKeyboardKey(
        2, 3, "1",
        keyCursorY == 3 && keyCursorX == 2
    );

    drawWideKey(
        3, 2, "SP",
        keyCursorY == 3 &&
        keyCursorX == 3
    );

    drawKeyboardKey(
        5, 3, "D",
        keyCursorY == 3 && keyCursorX == 5
    );

    drawWideKey(
        6, 2, "СВ",
        keyCursorY == 3 &&
        keyCursorX == 6
    );

    drawKeyboardKey(
        8, 3, "O",
        keyCursorY == 3 && keyCursorX == 8
    );

    drawKeyboardKey(
        9, 3, "X",
        keyCursorY == 3 && keyCursorX == 9
    );
}

// =====================================================
// ПОЛНАЯ ОТРИСОВКА
// =====================================================

static void drawKeyboard() {
    u8g2.clearBuffer();

    drawInputField();
    drawKeyboardStatus();

    for (uint8_t row = 0; row < 3; row++) {
        for (uint8_t col = 0; col < KEY_COLS; col++) {
            drawKeyboardKey(
                col,
                row,
                getCharacterKey(row, col),
                keyCursorY == row && keyCursorX == col
            );
        }
    }

    drawBottomRow();

    u8g2.sendBuffer();
}

// =====================================================
// ДОБАВЛЕНИЕ ТЕКСТА
// =====================================================

static void appendUtf8(const char* value) {
    if (value) {
        keyboardText += value;
    }
}

// =====================================================
// НОРМАЛИЗАЦИЯ НИЖНЕГО РЯДА
// =====================================================

static void normalizeBottomCursor() {
    if (keyCursorX == 4) keyCursorX = 3;
    if (keyCursorX == 7) keyCursorX = 6;
}

static void moveBottomLeft() {
    normalizeBottomCursor();

    switch (keyCursorX) {
        case 0: break;
        case 1: keyCursorX = 0; break;
        case 2: keyCursorX = 1; break;
        case 3: keyCursorX = 2; break;
        case 5: keyCursorX = 3; break;
        case 6: keyCursorX = 5; break;
        case 8: keyCursorX = 6; break;
        case 9: keyCursorX = 8; break;
    }
}

static void moveBottomRight() {
    normalizeBottomCursor();

    switch (keyCursorX) {
        case 0: keyCursorX = 1; break;
        case 1: keyCursorX = 2; break;
        case 2: keyCursorX = 3; break;
        case 3: keyCursorX = 5; break;
        case 5: keyCursorX = 6; break;
        case 6: keyCursorX = 8; break;
        case 8: keyCursorX = 9; break;
        case 9: break;
    }
}

static void moveToBottomRow() {
    if (keyCursorX <= 0) {
        keyCursorX = 0;
    } else if (keyCursorX == 1) {
        keyCursorX = 1;
    } else if (keyCursorX == 2) {
        keyCursorX = 2;
    } else if (keyCursorX <= 4) {
        keyCursorX = 3;
    } else if (keyCursorX == 5) {
        keyCursorX = 5;
    } else if (keyCursorX <= 7) {
        keyCursorX = 6;
    } else if (keyCursorX == 8) {
        keyCursorX = 8;
    } else {
        keyCursorX = 9;
    }
}

// =====================================================
// АКТИВАЦИЯ КЛАВИШИ
// =====================================================

static KeyboardResult activateCurrentKey() {
    if (keyCursorY < 3) {
        appendUtf8(
            getCharacterKey(keyCursorY, keyCursorX)
        );

        if (keyboardShift && !keyboardCaps) {
            keyboardShift = false;
        }

        return KEYBOARD_ACTIVE;
    }

    normalizeBottomCursor();

    switch (keyCursorX) {
        case 0:
            keyboardCaps = !keyboardCaps;
            keyboardShift = false;
            break;

        case 1:
            keyboardLanguage =
                keyboardLanguage == 0 ? 1 : 0;

            keyboardPage = 0;
            keyboardShift = false;
            break;

        case 2:
            keyboardPage = !keyboardPage;
            keyboardShift = false;
            break;

        case 3:
            keyboardText += ' ';
            break;

        case 5:
            eraseLastUtf8();
            break;

        case 6:
            keyboardMinimizedState = true;
            return KEYBOARD_MINIMIZED;

        case 8:
            keyboardOpenState = false;
            keyboardMinimizedState = false;
            keyboardLastResult = KEYBOARD_DONE;
            return KEYBOARD_DONE;

        case 9:
            keyboardOpenState = false;
            keyboardMinimizedState = false;
            keyboardLastResult = KEYBOARD_CANCELLED;
            return KEYBOARD_CANCELLED;
    }

    return KEYBOARD_ACTIVE;
}

// =====================================================
// ОТКРЫТИЕ
// =====================================================

void keyboardOpen(const String& initialText) {
    keyboardText = initialText;

    keyboardOpenState = true;
    keyboardMinimizedState = false;

    keyboardLanguage = 0;
    keyboardPage = 0;

    keyboardShift = false;
    keyboardCaps = false;

    keyCursorX = 0;
    keyCursorY = 0;

    keyboardLastResult = KEYBOARD_ACTIVE;

    drawKeyboard();
}

// =====================================================
// ГЛАВНЫЙ ЦИКЛ
// =====================================================

KeyboardResult keyboardLoop() {
    if (!keyboardOpenState) {
        return keyboardLastResult;
    }

    if (keyboardMinimizedState) {
        return KEYBOARD_MINIMIZED;
    }

    Btn b = buttonsRead();

    if (b == B_LEFT) {
        if (keyCursorY == 3) {
            moveBottomLeft();
        } else if (keyCursorX > 0) {
            keyCursorX--;
        }
    }

    else if (b == B_RIGHT) {
        if (keyCursorY == 3) {
            moveBottomRight();
        } else if (keyCursorX < KEY_COLS - 1) {
            keyCursorX++;
        }
    }

    else if (b == B_UP) {
        if (keyCursorY > 0) {
            if (keyCursorY == 3) {
                normalizeBottomCursor();

                if (keyCursorX == 3) keyCursorX = 4;
                if (keyCursorX == 6) keyCursorX = 7;
            }

            keyCursorY--;
        }
    }

    else if (b == B_DOWN) {
        if (keyCursorY < KEY_ROWS - 1) {
            keyCursorY++;

            if (keyCursorY == 3) {
                moveToBottomRow();
            }
        }
    }

    else if (b == B_OK) {
        KeyboardResult result = activateCurrentKey();

        if (result != KEYBOARD_ACTIVE) {
            return result;
        }
    }

    drawKeyboard();

    return KEYBOARD_ACTIVE;
}

// =====================================================
// СВОРАЧИВАНИЕ
// =====================================================

void keyboardMinimize() {
    if (!keyboardOpenState) return;

    keyboardMinimizedState = true;
}

// =====================================================
// ВОССТАНОВЛЕНИЕ
// =====================================================

void keyboardRestore() {
    if (!keyboardOpenState) return;

    keyboardMinimizedState = false;
    drawKeyboard();
}

// =====================================================
// ЗАКРЫТИЕ
// =====================================================

void keyboardClose() {
    keyboardOpenState = false;
    keyboardMinimizedState = false;
    keyboardLastResult = KEYBOARD_CANCELLED;
}

// =====================================================
// СОСТОЯНИЕ
// =====================================================

bool keyboardIsOpen() {
    return keyboardOpenState;
}

bool keyboardIsMinimized() {
    return keyboardMinimizedState;
}

// =====================================================
// ТЕКСТ
// =====================================================

const String& keyboardGetText() {
    return keyboardText;
}

void keyboardClear() {
    keyboardText = "";

    if (keyboardOpenState && !keyboardMinimizedState) {
        drawKeyboard();
    }
}
