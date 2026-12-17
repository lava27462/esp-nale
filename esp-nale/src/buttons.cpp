
#include "buttons.h"
#include "config.h"
#include <Arduino.h>

// GPIO берутся только из config.h:
// UP=2, DOWN=0, OK=1, LEFT=6, RIGHT=5.

static constexpr uint8_t KEY_COUNT = 5;

static constexpr uint8_t IDX_UP    = 0;
static constexpr uint8_t IDX_DOWN  = 1;
static constexpr uint8_t IDX_OK    = 2;
static constexpr uint8_t IDX_LEFT  = 3;
static constexpr uint8_t IDX_RIGHT = 4;

static const uint8_t keyPins[KEY_COUNT] = {
    BTN_UP, BTN_DOWN, BTN_OK, BTN_LEFT, BTN_RIGHT
};

static const Btn keyCodes[KEY_COUNT] = {
    B_UP, B_DOWN, B_OK, B_LEFT, B_RIGHT
};

static constexpr uint32_t DEBOUNCE_MS = 25;
static constexpr uint32_t REPEAT_DELAY_MS = 350;
static constexpr uint32_t REPEAT_INTERVAL_MS = 100;

static bool initialized = false;

static bool rawDown[KEY_COUNT] = {};
static bool stableDown[KEY_COUNT] = {};

static uint32_t lastEdge[KEY_COUNT] = {};
static uint32_t pressTime[KEY_COUNT] = {};

static uint8_t pressQueue = 0;

static int8_t repeatIndex = -1;
static uint32_t repeatStarted = 0;
static uint32_t repeatLast = 0;

Btn webBtnPress = BTN_NONE;
bool webExitFlag = false;


// --------------------------------------------------
// REPEAT
// --------------------------------------------------

static void clearRepeat() {
    repeatIndex = -1;
    repeatStarted = 0;
    repeatLast = 0;
}


// --------------------------------------------------
// INITIAL SYNC
// --------------------------------------------------

static void resyncState() {
    const uint32_t now = millis();

    for (uint8_t i = 0; i < KEY_COUNT; ++i) {
        const bool down = digitalRead(keyPins[i]) == LOW;

        rawDown[i] = down;
        stableDown[i] = down;

        lastEdge[i] = now;
        pressTime[i] = now;
    }

    pressQueue = 0;
    clearRepeat();
}


// --------------------------------------------------
// BUTTON SCAN
// --------------------------------------------------

static void scanKeys(uint32_t now) {
    for (uint8_t i = 0; i < KEY_COUNT; ++i) {
        const bool raw = digitalRead(keyPins[i]) == LOW;

        if (raw != rawDown[i]) {
            rawDown[i] = raw;
            lastEdge[i] = now;
        }

        if (stableDown[i] != rawDown[i] &&
            (uint32_t)(now - lastEdge[i]) >= DEBOUNCE_MS) {

            stableDown[i] = rawDown[i];

            if (stableDown[i]) {
                pressQueue |= (uint8_t)(1u << i);
                pressTime[i] = now;
            }
        }
    }
}


// --------------------------------------------------
// QUEUE
// --------------------------------------------------

static int8_t takePendingKey() {
    // Берём первое доступное событие.
    // OK приоритетнее UP, чтобы не терялось подтверждение.
    static const uint8_t priority[KEY_COUNT] = {
        IDX_OK,
        IDX_UP,
        IDX_DOWN,
        IDX_LEFT,
        IDX_RIGHT
    };

    for (uint8_t p = 0; p < KEY_COUNT; ++p) {
        const uint8_t i = priority[p];

        if (!(pressQueue & (1u << i))) {
            continue;
        }

        pressQueue &= (uint8_t)~(1u << i);
        return (int8_t)i;
    }

    return -1;
}


// --------------------------------------------------
// INIT
// --------------------------------------------------

void buttonsInit() {
    if (initialized) {
        return;
    }

    for (uint8_t i = 0; i < KEY_COUNT; ++i) {
        pinMode(keyPins[i], INPUT_PULLUP);
    }

    resyncState();

    webBtnPress = BTN_NONE;
    webExitFlag = false;

    initialized = true;
}


// --------------------------------------------------
// READ BUTTON
// --------------------------------------------------

Btn buttonsRead() {
    if (!initialized) {
        return BTN_NONE;
    }

    const uint32_t now = millis();

    scanKeys(now);

    // WebUI
    if (webBtnPress != BTN_NONE) {
        Btn result = webBtnPress;
        webBtnPress = BTN_NONE;
        return result;
    }

    // Новое нажатие
    const int8_t index = takePendingKey();

    if (index >= 0) {
        if (index == IDX_UP || index == IDX_DOWN) {
            repeatIndex = index;
            repeatStarted = now;
            repeatLast = now;
        } else {
            clearRepeat();
        }

        return keyCodes[index];
    }

    // Автоповтор UP/DOWN
    if (repeatIndex == IDX_UP || repeatIndex == IDX_DOWN) {
        if (stableDown[repeatIndex]) {
            if ((uint32_t)(now - repeatStarted) >= REPEAT_DELAY_MS &&
                (uint32_t)(now - repeatLast) >= REPEAT_INTERVAL_MS) {

                repeatLast = now;
                return keyCodes[repeatIndex];
            }
        } else {
            clearRepeat();
        }
    }

    return BTN_NONE;
}


// --------------------------------------------------
// HELD STATE
// --------------------------------------------------

bool buttonsHeld(Btn code) {
    if (!initialized) {
        return false;
    }

    for (uint8_t i = 0; i < KEY_COUNT; ++i) {
        if (keyCodes[i] == code) {
            return stableDown[i];
        }
    }

    return false;
}


// --------------------------------------------------
// EXIT COMBO
// --------------------------------------------------


bool buttonsExitCombo() {
    if (!initialized) {
        return false;
    }

    if (webExitFlag) {
        webExitFlag = false;
        clearRepeat();
        return true;
    }

    const uint32_t now = millis();

    scanKeys(now);

    // Обе кнопки должны быть зажаты.
    if (!(stableDown[IDX_UP] && stableDown[IDX_OK])) {
        return false;
    }

    // Запоминаем момент начала удержания комбинации.
    static uint32_t comboStart = 0;
    static bool comboActive = false;

    if (!comboActive) {
        comboActive = true;
        comboStart = now;
        return false;
    }

    // Удержание UP + OK в течение 1 секунды.
    if ((uint32_t)(now - comboStart) < 100) {
        return false;
    }

    comboActive = false;
    clearRepeat();

    pressQueue &= (uint8_t)~(
        (1u << IDX_UP) |
        (1u << IDX_OK)
    );

    return true;
}



// --------------------------------------------------
// SLEEP
// --------------------------------------------------

void buttonsSleepInit() {
    if (!initialized) {
        return;
    }

    resyncState();
}

void buttonsSleepTick() {}
void buttonsActivityTick() {}
