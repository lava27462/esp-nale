#include <Arduino.h>
#include <stdlib.h>

#include "arkanoid.h"
#include "menu.h"
#include "buttons.h"

// =====================================================
// ARKANOID — ESP-NALE
// OLED 128x64
// =====================================================

static constexpr uint8_t SCREEN_W = 128;
static constexpr uint8_t SCREEN_H = 64;

static constexpr uint8_t BRICK_COLS = 10;
static constexpr uint8_t BRICK_ROWS = 4;

static constexpr uint8_t BRICK_W = 11;
static constexpr uint8_t BRICK_H = 5;
static constexpr uint8_t BRICK_GAP = 1;

static constexpr uint8_t BRICK_START_X = 4;
static constexpr uint8_t BRICK_START_Y = 15;

static constexpr uint8_t PADDLE_W = 22;
static constexpr uint8_t PADDLE_H = 3;
static constexpr uint8_t PADDLE_Y = 58;

static constexpr uint8_t BALL_SIZE = 3;

static bool bricks[BRICK_ROWS][BRICK_COLS];

static float ballX = 64;
static float ballY = 45;

static float ballVX = 1.2f;
static float ballVY = -1.5f;

static int paddleX = 53;

static uint16_t score = 0;
static uint8_t bricksLeft = BRICK_ROWS * BRICK_COLS;

static bool gameOver = false;
static bool gameWon = false;
static bool gameRunning = false;

static unsigned long lastFrame = 0;

static constexpr unsigned long FRAME_DELAY = 18;

// =====================================================
// RESET
// =====================================================

static void resetArkanoid() {
    for (uint8_t row = 0; row < BRICK_ROWS; row++) {
        for (uint8_t col = 0; col < BRICK_COLS; col++) {
            bricks[row][col] = true;
        }
    }

    ballX = 64;
    ballY = 45;

    ballVX = 1.2f;
    ballVY = -1.5f;

    paddleX = 53;

    score = 0;
    bricksLeft = BRICK_ROWS * BRICK_COLS;

    gameOver = false;
    gameWon = false;

    lastFrame = millis();
}

// =====================================================
// DRAW BRICKS
// =====================================================

static void drawBricks() {
    for (uint8_t row = 0; row < BRICK_ROWS; row++) {
        for (uint8_t col = 0; col < BRICK_COLS; col++) {
            if (!bricks[row][col]) {
                continue;
            }

            uint8_t x = BRICK_START_X +
                col * (BRICK_W + BRICK_GAP);

            uint8_t y = BRICK_START_Y +
                row * (BRICK_H + 2);

            u8g2.drawFrame(x, y, BRICK_W, BRICK_H);
        }
    }
}

// =====================================================
// DRAW GAME
// =====================================================

static void drawArkanoid() {
    u8g2.clearBuffer();

    // Верхняя панель
    char scoreText[20];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "SCORE:%u",
        score
    );

    drawMyString(u8g2, 2, 9, scoreText);

    // Кирпичи
    drawBricks();

    // Ракетка
    u8g2.drawBox(
        paddleX,
        PADDLE_Y,
        PADDLE_W,
        PADDLE_H
    );

    // Мяч
    u8g2.drawBox(
        (int)ballX,
        (int)ballY,
        BALL_SIZE,
        BALL_SIZE
    );

    u8g2.sendBuffer();
}

// =====================================================
// END SCREEN
// =====================================================

static void drawEndScreen() {
    u8g2.clearBuffer();

    if (gameWon) {
        drawMyString(u8g2, 34, 15, "YOU WIN!");
    } else {
        drawMyString(u8g2, 29, 15, "GAME OVER");
    }

    char scoreText[20];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "SCORE: %u",
        score
    );

    drawMyString(u8g2, 34, 30, scoreText);

    drawMyString(u8g2, 5, 48, "OK - RESTART");
    drawMyString(u8g2, 5, 61, "UP+OK - EXIT");

    u8g2.sendBuffer();
}

// =====================================================
// PADDLE
// =====================================================

static void updatePaddle() {
    if (buttonsHeld(B_LEFT)) {
        paddleX -= 2;
    }

    if (buttonsHeld(B_RIGHT)) {
        paddleX += 2;
    }

    if (paddleX < 0) {
        paddleX = 0;
    }

    if (paddleX > SCREEN_W - PADDLE_W) {
        paddleX = SCREEN_W - PADDLE_W;
    }
}

// =====================================================
// BRICK COLLISION
// =====================================================

static void checkBrickCollision() {
    for (uint8_t row = 0; row < BRICK_ROWS; row++) {
        for (uint8_t col = 0; col < BRICK_COLS; col++) {
            if (!bricks[row][col]) {
                continue;
            }

            int brickX = BRICK_START_X +
                col * (BRICK_W + BRICK_GAP);

            int brickY = BRICK_START_Y +
                row * (BRICK_H + 2);

            bool collision =
                ballX + BALL_SIZE > brickX &&
                ballX < brickX + BRICK_W &&
                ballY + BALL_SIZE > brickY &&
                ballY < brickY + BRICK_H;

            if (collision) {
                bricks[row][col] = false;

                ballVY = -ballVY;

                score += 10;
                bricksLeft--;

                if (bricksLeft == 0) {
                    gameWon = true;
                    gameOver = true;
                }

                return;
            }
        }
    }
}

// =====================================================
// BALL MOVEMENT
// =====================================================

static void updateBall() {
    ballX += ballVX;
    ballY += ballVY;

    // Левая стена
    if (ballX <= 0) {
        ballX = 0;
        ballVX = abs(ballVX);
    }

    // Правая стена
    if (ballX >= SCREEN_W - BALL_SIZE) {
        ballX = SCREEN_W - BALL_SIZE;
        ballVX = -abs(ballVX);
    }

    // Верхняя стена
    if (ballY <= 11) {
        ballY = 11;
        ballVY = abs(ballVY);
    }

    // Столкновение с ракеткой
    if (ballVY > 0 &&
        ballY + BALL_SIZE >= PADDLE_Y &&
        ballY <= PADDLE_Y + PADDLE_H &&
        ballX + BALL_SIZE >= paddleX &&
        ballX <= paddleX + PADDLE_W) {

        ballY = PADDLE_Y - BALL_SIZE;

        // Угол отскока зависит от места попадания
        float paddleCenter = paddleX + PADDLE_W / 2.0f;
        float ballCenter = ballX + BALL_SIZE / 2.0f;

        float offset = (ballCenter - paddleCenter) /
            (PADDLE_W / 2.0f);

        ballVX = offset * 2.0f;

        if (ballVX > 2.0f) ballVX = 2.0f;
        if (ballVX < -2.0f) ballVX = -2.0f;

        ballVY = -1.8f;
    }

    // Столкновение с кирпичами
    checkBrickCollision();

    // Мяч упал вниз
    if (ballY > SCREEN_H) {
        gameOver = true;
        gameWon = false;
    }
}

// =====================================================
// PUBLIC FUNCTIONS
// =====================================================

void arkanoidStart() {
    gameRunning = true;

    resetArkanoid();
    drawArkanoid();
}

void arkanoidLoop() {
    if (!gameRunning) {
        return;
    }

    // Выход из игры
    if (buttonsExitCombo()) {
        arkanoidStop();
        menuForceExit();
        return;
    }

    // Экран победы или проигрыша
    if (gameOver) {
        drawEndScreen();

        if (buttonsRead() == B_OK) {
            resetArkanoid();
            drawArkanoid();
        }

        return;
    }

    updatePaddle();

    unsigned long now = millis();

    if (now - lastFrame >= FRAME_DELAY) {
        lastFrame = now;

        updateBall();

        if (gameOver) {
            drawEndScreen();
        } else {
            drawArkanoid();
        }
    }
}

void arkanoidStop() {
    gameRunning = false;
    gameOver = false;
    gameWon = false;
}