#include <Arduino.h>
#include <stdlib.h>
#include <stdio.h>

#include "flappy_bird.h"
#include "menu.h"
#include "buttons.h"


static constexpr int SCREEN_W = 128;
static constexpr int GAME_TOP = 12;
static constexpr int GROUND_Y = 62;

static constexpr int BIRD_X = 25;

static constexpr int PIPE_W = 12;
static constexpr int PIPE_GAP = 32;
static constexpr int PIPE_SPACING = 64;

static constexpr unsigned long FRAME_DELAY = 30;

static constexpr float GRAVITY = 0.12f;
static constexpr float FLAP_POWER = -2.1f;
static constexpr float MAX_FALL_SPEED = 2.2f;

struct Pipe {
    int x;
    int gapY;
    bool passed;
};

static Pipe pipes[3];

static float birdY = 32;
static float birdVelocity = 0;

static uint16_t score = 0;

static bool gameOver = false;
static bool gameRunning = false;

static unsigned long lastFrame = 0;

// =====================================================
// RANDOM PIPE POSITION
// =====================================================

static int randomGapY() {
    return random(32, 43);
}

static void resetPipe(Pipe &pipe, int x) {
    pipe.x = x;
    pipe.gapY = randomGapY();
    pipe.passed = false;
}

// =====================================================
// RESET GAME
// =====================================================

static void resetFlappy() {
    birdY = 34;
    birdVelocity = 0;

    score = 0;
    gameOver = false;

    resetPipe(pipes[0], 95);
    resetPipe(pipes[1], 95 + PIPE_SPACING);
    resetPipe(pipes[2], 95 + PIPE_SPACING * 2);

    lastFrame = millis();
}

// =====================================================
// DRAW BIRD
// =====================================================

static void drawBird() {
    int y = (int)birdY;

    u8g2.drawDisc(BIRD_X, y, 3);

    // Глаз
    u8g2.setDrawColor(0);
    u8g2.drawPixel(BIRD_X + 1, y - 1);
    u8g2.setDrawColor(1);

    // Клюв
    u8g2.drawLine(
        BIRD_X + 3,
        y,
        BIRD_X + 5,
        y + 1
    );

    // Крыло
    u8g2.drawPixel(BIRD_X - 1, y + 1);
}

// =====================================================
// DRAW PIPES
// =====================================================

static void drawPipes() {
    for (uint8_t i = 0; i < 3; i++) {
        int topHeight = pipes[i].gapY - PIPE_GAP / 2;
        int bottomY = pipes[i].gapY + PIPE_GAP / 2;

        // Верхняя труба
        if (topHeight > GAME_TOP) {
            u8g2.drawBox(
                pipes[i].x,
                GAME_TOP,
                PIPE_W,
                topHeight - GAME_TOP
            );
        }

        // Нижняя труба
        if (bottomY < GROUND_Y) {
            u8g2.drawBox(
                pipes[i].x,
                bottomY,
                PIPE_W,
                GROUND_Y - bottomY
            );
        }

        // Края труб
        u8g2.drawFrame(
            pipes[i].x,
            topHeight - 2,
            PIPE_W,
            2
        );

        u8g2.drawFrame(
            pipes[i].x,
            bottomY,
            PIPE_W,
            2
        );
    }
}

// =====================================================
// DRAW GAME
// =====================================================

static void drawFlappy() {
    u8g2.clearBuffer();

    char scoreText[16];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "SCORE:%u",
        (unsigned)score
    );

    drawMyString(u8g2, 2, 9, scoreText);

    drawPipes();
    drawBird();

    u8g2.drawHLine(0, GROUND_Y, SCREEN_W);

    u8g2.sendBuffer();
}

// =====================================================
// GAME OVER SCREEN
// =====================================================

static void drawGameOver() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 29, 13, "GAME OVER");

    char scoreText[20];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "SCORE: %u",
        (unsigned)score
    );

    drawMyString(u8g2, 32, 29, scoreText);

    drawMyString(u8g2, 5, 47, "OK - RESTART");
    drawMyString(u8g2, 5, 61, "UP+OK - EXIT");

    u8g2.sendBuffer();
}

// =====================================================
// COLLISION
// =====================================================

static bool checkPipeCollision(const Pipe &pipe) {
    int birdLeft = BIRD_X - 2;
    int birdRight = BIRD_X + 2;

    int birdTop = (int)birdY - 2;
    int birdBottom = (int)birdY + 2;

    int pipeLeft = pipe.x;
    int pipeRight = pipe.x + PIPE_W;

    if (birdRight < pipeLeft || birdLeft > pipeRight) {
        return false;
    }

    int gapTop = pipe.gapY - PIPE_GAP / 2;
    int gapBottom = pipe.gapY + PIPE_GAP / 2;

    if (birdTop < gapTop || birdBottom > gapBottom) {
        return true;
    }

    return false;
}

// =====================================================
// UPDATE PIPES
// =====================================================

static void updatePipes() {
    for (uint8_t i = 0; i < 3; i++) {

        // Теперь трубы движутся медленнее
        pipes[i].x -= 1;

        // Начисление очка
        if (!pipes[i].passed &&
            pipes[i].x + PIPE_W < BIRD_X) {

            pipes[i].passed = true;
            score++;
        }

        // Перемещение трубы за правый край
        if (pipes[i].x + PIPE_W < 0) {
            int maxX = pipes[0].x;

            for (uint8_t j = 1; j < 3; j++) {
                if (pipes[j].x > maxX) {
                    maxX = pipes[j].x;
                }
            }

            resetPipe(pipes[i], maxX + PIPE_SPACING);
        }

        if (checkPipeCollision(pipes[i])) {
            gameOver = true;
            return;
        }
    }
}

// =====================================================
// UPDATE BIRD
// =====================================================

static void updateBird() {
    birdVelocity += GRAVITY;

    // Ограничение скорости падения
    if (birdVelocity > MAX_FALL_SPEED) {
        birdVelocity = MAX_FALL_SPEED;
    }

    birdY += birdVelocity;

    // Верхняя граница
    if (birdY - 3 < GAME_TOP) {
        birdY = GAME_TOP + 3;
        birdVelocity = 0;
    }

    // Земля
    if (birdY + 3 >= GROUND_Y) {
        gameOver = true;
    }
}

// =====================================================
// PUBLIC FUNCTIONS
// =====================================================

void flappyStart() {
    randomSeed(micros());

    gameRunning = true;

    resetFlappy();
    drawFlappy();
}

void flappyLoop() {
    if (!gameRunning) {
        return;
    }

    // Выход обрабатывает games.cpp.
    // Здесь нельзя вызывать menuForceExit().

    // Экран проигрыша
    if (gameOver) {
        Btn button = buttonsRead();

        if (button == B_OK) {
            resetFlappy();
            drawFlappy();
        }

        return;
    }

    // Прыжок
    Btn button = buttonsRead();

    if (button == B_UP || button == B_OK) {
        birdVelocity = FLAP_POWER;
    }

    unsigned long now = millis();

    if (now - lastFrame >= FRAME_DELAY) {
        lastFrame = now;

        updateBird();

        if (!gameOver) {
            updatePipes();
        }

        if (gameOver) {
            drawGameOver();
        } else {
            drawFlappy();
        }
    }
}

void flappyStop() {
    gameRunning = false;
    gameOver = false;
    birdVelocity = 0;
}
