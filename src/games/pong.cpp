#include <Arduino.h>
#include <stdlib.h>

#include "pong.h"
#include "menu.h"
#include "buttons.h"

// =====================================================
// PING PONG — ESP-NALE
// OLED 128x64
// Игрок слева, компьютер справа
// =====================================================

static constexpr int SCREEN_W = 128;
static constexpr int SCREEN_H = 64;

static constexpr int TOP_Y = 13;
static constexpr int BOTTOM_Y = 63;

static constexpr int PADDLE_W = 3;
static constexpr int PADDLE_H = 15;

static constexpr int BALL_SIZE = 3;

static constexpr int PLAYER_X = 5;
static constexpr int AI_X = 120;

static constexpr unsigned long FRAME_DELAY = 20;

// =====================================================
// GAME STATE
// =====================================================

static float ballX = 64;
static float ballY = 32;

static float ballVX = 1.5f;
static float ballVY = 1.0f;

static int playerY = 24;
static int aiY = 24;

static uint16_t playerScore = 0;
static uint16_t aiScore = 0;

static bool gameOver = false;
static bool gameRunning = false;

static unsigned long lastFrame = 0;

// =====================================================
// RESET BALL
// =====================================================

static void resetBall(int direction) {
    ballX = 64;
    ballY = 32;

    ballVX = 1.5f * direction;
    ballVY = random(-10, 11) / 10.0f;

    if (ballVY > -0.4f && ballVY < 0.4f) {
        ballVY = 0.8f;
    }
}

// =====================================================
// RESET GAME
// =====================================================

static void resetPong() {
    playerY = 24;
    aiY = 24;

    playerScore = 0;
    aiScore = 0;

    gameOver = false;

    resetBall(random(0, 2) == 0 ? -1 : 1);

    lastFrame = millis();
}

// =====================================================
// DRAW FIELD
// =====================================================

static void drawField() {
    // Центральная пунктирная линия
    for (int y = TOP_Y; y < BOTTOM_Y; y += 6) {
        u8g2.drawVLine(64, y, 3);
    }

    // Ракетки
    u8g2.drawBox(
        PLAYER_X,
        playerY,
        PADDLE_W,
        PADDLE_H
    );

    u8g2.drawBox(
        AI_X,
        aiY,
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
}

// =====================================================
// DRAW GAME
// =====================================================

static void drawPong() {
    u8g2.clearBuffer();

    char scoreText[20];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "%u : %u",
        playerScore,
        aiScore
    );

    drawMyString(u8g2, 53, 9, scoreText);

    drawField();

    u8g2.sendBuffer();
}

// =====================================================
// GAME OVER
// =====================================================

static void drawGameOver() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 35, 13, "GAME OVER");

    char scoreText[20];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "%u : %u",
        playerScore,
        aiScore
    );

    drawMyString(u8g2, 51, 29, scoreText);

    if (playerScore > aiScore) {
        drawMyString(u8g2, 36, 40, "YOU WIN!");
    } else {
        drawMyString(u8g2, 36, 40, "YOU LOSE!");
    }

    drawMyString(u8g2, 5, 53, "OK - RESTART");
    drawMyString(u8g2, 5, 63, "UP+OK - EXIT");

    u8g2.sendBuffer();
}

// =====================================================
// PLAYER INPUT
// =====================================================

static void updatePlayer() {
    if (buttonsHeld(B_UP)) {
        playerY -= 2;
    }

    if (buttonsHeld(B_DOWN)) {
        playerY += 2;
    }

    if (playerY < TOP_Y) {
        playerY = TOP_Y;
    }

    if (playerY > BOTTOM_Y - PADDLE_H) {
        playerY = BOTTOM_Y - PADDLE_H;
    }
}

// =====================================================
// AI MOVEMENT
// =====================================================

static void updateAI() {
    int ballCenter = (int)ballY + BALL_SIZE / 2;
    int aiCenter = aiY + PADDLE_H / 2;

    // ИИ двигается к мячу, но не идеально
    if (ballVX > 0) {
        if (aiCenter < ballCenter - 2) {
            aiY += 1;
        } else if (aiCenter > ballCenter + 2) {
            aiY -= 1;
        }
    }

    if (aiY < TOP_Y) {
        aiY = TOP_Y;
    }

    if (aiY > BOTTOM_Y - PADDLE_H) {
        aiY = BOTTOM_Y - PADDLE_H;
    }
}

// =====================================================
// PADDLE COLLISION
// =====================================================

static void checkPaddleCollision() {
    // Левая ракетка
    if (ballVX < 0 &&
        ballX <= PLAYER_X + PADDLE_W &&
        ballX + BALL_SIZE >= PLAYER_X &&
        ballY + BALL_SIZE >= playerY &&
        ballY <= playerY + PADDLE_H) {

        ballX = PLAYER_X + PADDLE_W;

        ballVX = -ballVX * 1.05f;

        float offset =
            (ballY + BALL_SIZE / 2.0f) -
            (playerY + PADDLE_H / 2.0f);

        ballVY = offset * 0.16f;
    }

    // Правая ракетка
    if (ballVX > 0 &&
        ballX + BALL_SIZE >= AI_X &&
        ballX <= AI_X + PADDLE_W &&
        ballY + BALL_SIZE >= aiY &&
        ballY <= aiY + PADDLE_H) {

        ballX = AI_X - BALL_SIZE;

        ballVX = -ballVX * 1.05f;

        float offset =
            (ballY + BALL_SIZE / 2.0f) -
            (aiY + PADDLE_H / 2.0f);

        ballVY = offset * 0.16f;
    }

    // Ограничиваем скорость
    if (ballVX > 3.0f) ballVX = 3.0f;
    if (ballVX < -3.0f) ballVX = -3.0f;

    if (ballVY > 2.5f) ballVY = 2.5f;
    if (ballVY < -2.5f) ballVY = -2.5f;
}

// =====================================================
// BALL MOVEMENT
// =====================================================

static void updateBall() {
    ballX += ballVX;
    ballY += ballVY;

    // Верхняя граница
    if (ballY <= TOP_Y) {
        ballY = TOP_Y;
        ballVY = -ballVY;
    }

    // Нижняя граница
    if (ballY + BALL_SIZE >= BOTTOM_Y) {
        ballY = BOTTOM_Y - BALL_SIZE;
        ballVY = -ballVY;
    }

    checkPaddleCollision();

    // Игрок пропустил мяч
    if (ballX + BALL_SIZE < 0) {
        aiScore++;

        if (aiScore >= 5) {
            gameOver = true;
        } else {
            resetBall(1);
        }
    }

    // Компьютер пропустил мяч
    if (ballX > SCREEN_W) {
        playerScore++;

        if (playerScore >= 5) {
            gameOver = true;
        } else {
            resetBall(-1);
        }
    }
}

// =====================================================
// PUBLIC FUNCTIONS
// =====================================================

void pongStart() {
    gameRunning = true;

    randomSeed(micros());

    resetPong();
    drawPong();
}

void pongLoop() {
    if (!gameRunning) {
        return;
    }

    // Выход из игры
    if (buttonsExitCombo()) {
        pongStop();
        menuForceExit();
        return;
    }

    // Конец матча
    if (gameOver) {
        drawGameOver();

        if (buttonsRead() == B_OK) {
            resetPong();
            drawPong();
        }

        return;
    }

    unsigned long now = millis();

    if (now - lastFrame < FRAME_DELAY) {
        return;
    }

    lastFrame = now;

    updatePlayer();
    updateAI();
    updateBall();

    if (gameOver) {
        drawGameOver();
    } else {
        drawPong();
    }
}

void pongStop() {
    gameRunning = false;
    gameOver = false;
}