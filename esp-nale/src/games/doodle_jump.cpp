#include <Arduino.h>
#include <stdlib.h>

#include "doodle_jump.h"
#include "menu.h"
#include "buttons.h"

// =====================================================
// DOODLE JUMP — ESP-NALE
// OLED 128x64
// =====================================================

static constexpr int SCREEN_W = 128;
static constexpr int SCREEN_H = 64;

static constexpr int PLAYER_W = 7;
static constexpr int PLAYER_H = 7;

static constexpr int PLATFORM_W = 23;
static constexpr int PLATFORM_H = 3;

static constexpr uint8_t PLATFORM_COUNT = 6;

static constexpr float GRAVITY = 0.13f;
static constexpr float JUMP_POWER = -3.2f;
static constexpr float MOVE_SPEED = 1.8f;

static constexpr unsigned long FRAME_DELAY = 25;

struct Platform {
    float x;
    float y;
};

static Platform platforms[PLATFORM_COUNT];

static float playerX = 60;
static float playerY = 40;

static float velocityY = 0;
static float cameraY = 0;

static uint16_t score = 0;
static uint16_t bestScore = 0;

static bool gameOver = false;
static bool gameRunning = false;

static unsigned long lastFrame = 0;

// =====================================================
// RANDOM PLATFORM
// =====================================================

static void createPlatform(uint8_t index, float y) {
    platforms[index].x = random(0, SCREEN_W - PLATFORM_W);
    platforms[index].y = y;
}

// =====================================================
// RESET GAME
// =====================================================

static void resetDoodle() {
    playerX = 60;
    playerY = 40;

    velocityY = JUMP_POWER;
    cameraY = 0;

    score = 0;
    gameOver = false;

    createPlatform(0, 55);

    for (uint8_t i = 1; i < PLATFORM_COUNT; i++) {
        createPlatform(i, 55 - i * 15);
    }

    lastFrame = millis();
}

// =====================================================
// DRAW PLAYER
// =====================================================

static void drawPlayer() {
    int screenY = (int)(playerY - cameraY);

    // Тело персонажа
    u8g2.drawFrame(
        (int)playerX,
        screenY,
        PLAYER_W,
        PLAYER_H
    );

    // Глаза
    u8g2.drawPixel((int)playerX + 2, screenY + 2);
    u8g2.drawPixel((int)playerX + 5, screenY + 2);

    // Ноги
    u8g2.drawHLine(
        (int)playerX + 1,
        screenY + PLAYER_H,
        2
    );

    u8g2.drawHLine(
        (int)playerX + 4,
        screenY + PLAYER_H,
        2
    );
}

// =====================================================
// DRAW PLATFORMS
// =====================================================

static void drawPlatforms() {
    for (uint8_t i = 0; i < PLATFORM_COUNT; i++) {
        int screenY = (int)(platforms[i].y - cameraY);

        if (screenY < -PLATFORM_H ||
            screenY > SCREEN_H) {
            continue;
        }

        u8g2.drawBox(
            (int)platforms[i].x,
            screenY,
            PLATFORM_W,
            PLATFORM_H
        );
    }
}

// =====================================================
// DRAW GAME
// =====================================================

static void drawDoodle() {
    u8g2.clearBuffer();

    char scoreText[20];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "SCORE:%u",
        score
    );

    drawMyString(u8g2, 2, 9, scoreText);

    drawPlatforms();
    drawPlayer();

    u8g2.sendBuffer();
}

// =====================================================
// GAME OVER
// =====================================================

static void drawGameOver() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 29, 13, "GAME OVER");

    char scoreText[20];

    snprintf(
        scoreText,
        sizeof(scoreText),
        "SCORE: %u",
        score
    );

    drawMyString(u8g2, 32, 29, scoreText);

    char bestText[20];

    snprintf(
        bestText,
        sizeof(bestText),
        "BEST: %u",
        bestScore
    );

    drawMyString(u8g2, 32, 40, bestText);

    drawMyString(u8g2, 5, 53, "OK - RESTART");
    drawMyString(u8g2, 5, 63, "UP+OK - EXIT");

    u8g2.sendBuffer();
}

// =====================================================
// PLAYER MOVEMENT
// =====================================================

static void updatePlayer() {
    if (buttonsHeld(B_LEFT)) {
        playerX -= MOVE_SPEED;
    }

    if (buttonsHeld(B_RIGHT)) {
        playerX += MOVE_SPEED;
    }

    // Переход через края экрана
    if (playerX < -PLAYER_W) {
        playerX = SCREEN_W;
    }

    if (playerX > SCREEN_W) {
        playerX = -PLAYER_W;
    }
}

// =====================================================
// PLATFORM COLLISION
// =====================================================

static void checkPlatformCollision(float oldY) {
    if (velocityY <= 0) {
        return;
    }

    float oldBottom = oldY + PLAYER_H;
    float newBottom = playerY + PLAYER_H;

    for (uint8_t i = 0; i < PLATFORM_COUNT; i++) {
        float platformTop = platforms[i].y;

        bool crossedPlatform =
            oldBottom <= platformTop &&
            newBottom >= platformTop;

        bool horizontalOverlap =
            playerX + PLAYER_W > platforms[i].x &&
            playerX < platforms[i].x + PLATFORM_W;

        if (crossedPlatform && horizontalOverlap) {
            playerY = platformTop - PLAYER_H;
            velocityY = JUMP_POWER;
            return;
        }
    }
}

// =====================================================
// CAMERA
// =====================================================

static void updateCamera() {
    float playerScreenY = playerY - cameraY;

    if (playerScreenY < 24) {
        cameraY = playerY - 24;
    }

    int currentScore = (int)(-cameraY);

    if (currentScore > score) {
        score = currentScore;

        if (score > bestScore) {
            bestScore = score;
        }
    }
}

// =====================================================
// RECYCLE PLATFORMS
// =====================================================

static void updatePlatforms() {
    float highestY = platforms[0].y;

    for (uint8_t i = 1; i < PLATFORM_COUNT; i++) {
        if (platforms[i].y < highestY) {
            highestY = platforms[i].y;
        }
    }

    for (uint8_t i = 0; i < PLATFORM_COUNT; i++) {
        float screenY = platforms[i].y - cameraY;

        if (screenY > SCREEN_H) {
            highestY -= random(12, 19);
            createPlatform(i, highestY);
        }
    }
}

// =====================================================
// PHYSICS
// =====================================================

static void updatePhysics() {
    float oldY = playerY;

    velocityY += GRAVITY;
    playerY += velocityY;

    checkPlatformCollision(oldY);

    updateCamera();
    updatePlatforms();

    // Падение ниже экрана
    if (playerY - cameraY > SCREEN_H) {
        gameOver = true;
    }
}

// =====================================================
// PUBLIC FUNCTIONS
// =====================================================

void doodleStart() {
    randomSeed(micros());

    gameRunning = true;

    resetDoodle();
    drawDoodle();
}

void doodleLoop() {
    if (!gameRunning) {
        return;
    }

    // Выход из игры
    if (buttonsExitCombo()) {
        doodleStop();
        menuForceExit();
        return;
    }

    // Проигрыш
    if (gameOver) {
        drawGameOver();

        if (buttonsRead() == B_OK) {
            resetDoodle();
            drawDoodle();
        }

        return;
    }

    unsigned long now = millis();

    if (now - lastFrame < FRAME_DELAY) {
        return;
    }

    lastFrame = now;

    updatePlayer();
    updatePhysics();

    if (gameOver) {
        drawGameOver();
    } else {
        drawDoodle();
    }
}

void doodleStop() {
    gameRunning = false;
    gameOver = false;
}