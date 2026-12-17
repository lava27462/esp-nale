
#include <Arduino.h>

#include "games.h"
#include "menu.h"
#include "buttons.h"

#include "snake.h"
#include "arkanoid.h"
#include "flappy_bird.h"
#include "pong.h"
#include "doodle_jump.h"

// =====================================================
// GAMES MANAGER — ESP-NALE
// =====================================================

enum GamesScreen {
    GAMES_LIST,
    GAMES_OPTIONS,
    GAMES_PLAYING
};

enum GameID {
    GAME_SNAKE,
    GAME_ARKANOID,
    GAME_FLAPPY,
    GAME_PONG,
    GAME_DOODLE,
    GAME_COUNT
};

static const char* gameNames[GAME_COUNT] = {
    "Змейка",
    "Арканоид",
    "Flappy Bird",
    "Ping Pong",
    "Doodle Jump"
};

static GamesScreen currentScreen = GAMES_LIST;

static uint8_t gameCursor = 0;
static uint8_t listScroll = 0;
static uint8_t optionCursor = 0;

static bool gamesRunning = false;

// =====================================================
// DRAW GAME LIST
// =====================================================

static void drawGamesList() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 10, "Игры");

    for (uint8_t i = 0; i < 4; i++) {
        uint8_t index = listScroll + i;

        if (index >= GAME_COUNT) {
            break;
        }

        int y = 23 + i * 10;

        if (index == gameCursor) {
            u8g2.drawBox(0, y - 8, 128, 10);
            drawMyString(u8g2, 3, y, gameNames[index], 0);
        } else {
            drawMyString(u8g2, 3, y, gameNames[index]);
        }
    }

    u8g2.sendBuffer();
}

// =====================================================
// DRAW OPTIONS
// =====================================================

static void drawGameOptions() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 10, "Игра:");
    drawMyString(u8g2, 2, 24, gameNames[gameCursor]);

    if (optionCursor == 0) {
        u8g2.drawBox(0, 29, 128, 13);
        drawMyString(u8g2, 4, 39, "Играть", 0);
        drawMyString(u8g2, 4, 53, "Назад");
    } else {
        u8g2.drawBox(0, 43, 128, 13);
        drawMyString(u8g2, 4, 39, "Играть");
        drawMyString(u8g2, 4, 53, "Назад", 0);
    }

    u8g2.sendBuffer();
}

// =====================================================
// START SELECTED GAME
// =====================================================

static void startSelectedGame() {
    switch (gameCursor) {
        case GAME_SNAKE:
            snakeStart();
            break;

        case GAME_ARKANOID:
            arkanoidStart();
            break;

        case GAME_FLAPPY:
            flappyStart();
            break;

        case GAME_PONG:
            pongStart();
            break;

        case GAME_DOODLE:
            doodleStart();
            break;

        default:
            return;
    }

    currentScreen = GAMES_PLAYING;
}

// =====================================================
// GAME LOOP
// =====================================================

static void runSelectedGame() {
    switch (gameCursor) {
        case GAME_SNAKE:
            snakeLoop();
            break;

        case GAME_ARKANOID:
            arkanoidLoop();
            break;

        case GAME_FLAPPY:
            flappyLoop();
            break;

        case GAME_PONG:
            pongLoop();
            break;

        case GAME_DOODLE:
            doodleLoop();
            break;

        default:
            break;
    }
}

// =====================================================
// STOP SELECTED GAME
// =====================================================

static void stopSelectedGame() {
    switch (gameCursor) {
        case GAME_SNAKE:
            snakeStop();
            break;

        case GAME_ARKANOID:
            arkanoidStop();
            break;

        case GAME_FLAPPY:
            flappyStop();
            break;

        case GAME_PONG:
            pongStop();
            break;

        case GAME_DOODLE:
            doodleStop();
            break;

        default:
            break;
    }
}

// =====================================================
// PUBLIC FUNCTIONS
// =====================================================

void gamesStart() {
    gamesRunning = true;

    currentScreen = GAMES_LIST;

    gameCursor = 0;
    listScroll = 0;
    optionCursor = 0;

    drawGamesList();
}

void gamesLoop() {
    if (!gamesRunning) {
        return;
    }

    // -------------------------------------------------
    // GAME RUNNING
    // -------------------------------------------------

    if (currentScreen == GAMES_PLAYING) {

        if (buttonsExitCombo()) {
            stopSelectedGame();

            currentScreen = GAMES_OPTIONS;
            optionCursor = 1;

            drawGameOptions();
            return;
        }

        runSelectedGame();
        return;
    }

    Btn button = buttonsRead();

    // -------------------------------------------------
    // GAME LIST
    // -------------------------------------------------

    if (currentScreen == GAMES_LIST) {

        if (button == B_UP) {
            if (gameCursor > 0) {
                gameCursor--;
            }

            if (gameCursor < listScroll) {
                listScroll = gameCursor;
            }

            drawGamesList();
        }

        else if (button == B_DOWN) {
            if (gameCursor < GAME_COUNT - 1) {
                gameCursor++;
            }

            if (gameCursor >= listScroll + 4) {
                listScroll = gameCursor - 3;
            }

            drawGamesList();
        }

        else if (button == B_OK) {
            currentScreen = GAMES_OPTIONS;
            optionCursor = 0;
            drawGameOptions();
        }

        else if (button == B_LEFT) {
            gamesStop();
            menuForceExit();
        }

        return;
    }

    // -------------------------------------------------
    // GAME OPTIONS
    // -------------------------------------------------

    if (currentScreen == GAMES_OPTIONS) {

        if (button == B_UP) {
            optionCursor = 0;
            drawGameOptions();
        }

        else if (button == B_DOWN) {
            optionCursor = 1;
            drawGameOptions();
        }

        else if (button == B_OK) {

            if (optionCursor == 0) {
                startSelectedGame();
            } else {
                currentScreen = GAMES_LIST;
                drawGamesList();
            }
        }

        else if (button == B_LEFT) {
            currentScreen = GAMES_LIST;
            drawGamesList();
        }

        return;
    }
}

void gamesStop() {
    if (currentScreen == GAMES_PLAYING) {
        stopSelectedGame();
    }

    gamesRunning = false;
    currentScreen = GAMES_LIST;

    gameCursor = 0;
    listScroll = 0;
    optionCursor = 0;
}
