#include <Arduino.h>
#include <stdlib.h>

#include "snake.h"
#include "menu.h"
#include "buttons.h"

// =====================================================
// SNAKE — ESP-NALE
// OLED 128x64
// =====================================================

static constexpr uint8_t CELL_SIZE = 4;
static constexpr uint8_t FIELD_X = 0;
static constexpr uint8_t FIELD_Y = 12;

static constexpr uint8_t GRID_W = 32;
static constexpr uint8_t GRID_H = 13;

static constexpr uint16_t MAX_SNAKE = GRID_W * GRID_H;

struct SnakePoint {
    int8_t x;
    int8_t y;
};

enum SnakeDirection {
    SNAKE_UP,
    SNAKE_DOWN,
    SNAKE_LEFT,
    SNAKE_RIGHT
};

static SnakePoint snake[MAX_SNAKE];

static uint16_t snakeLength = 0;

static SnakePoint food;

static SnakeDirection direction = SNAKE_RIGHT;
static SnakeDirection nextDirection = SNAKE_RIGHT;

static uint16_t score = 0;

static bool gameOver = false;
static bool gameRunning = false;

static unsigned long lastMove = 0;
static constexpr unsigned long MOVE_DELAY = 150;

// =====================================================
// RANDOM FOOD
// =====================================================

static bool snakeContains(int8_t x, int8_t y) {
    for (uint16_t i = 0; i < snakeLength; i++) {
        if (snake[i].x == x && snake[i].y == y) {
            return true;
        }
    }

    return false;
}

static void spawnFood() {
    if (snakeLength >= MAX_SNAKE) {
        gameOver = true;
        return;
    }

    for (uint16_t attempt = 0; attempt < 500; attempt++) {
        int8_t x = random(0, GRID_W);
        int8_t y = random(0, GRID_H);

        if (!snakeContains(x, y)) {
            food.x = x;
            food.y = y;
            return;
        }
    }

    gameOver = true;
}

// =====================================================
// GAME INIT
// =====================================================

static void resetSnake() {
    snakeLength = 3;

    snake[0] = { 16, 6 };
    snake[1] = { 15, 6 };
    snake[2] = { 14, 6 };

    direction = SNAKE_RIGHT;
    nextDirection = SNAKE_RIGHT;

    score = 0;
    gameOver = false;

    lastMove = millis();

    spawnFood();
}

// =====================================================
// DRAW
// =====================================================

static void drawSnake() {
    u8g2.clearBuffer();

    // Верхняя панель
    drawMyString(u8g2, 1, 9, "SNAKE");

    char scoreText[16];
    snprintf(scoreText, sizeof(scoreText), "SCORE:%u", score);

    drawMyString(u8g2, 73, 9, scoreText);

    // Еда
    u8g2.drawBox(
        FIELD_X + food.x * CELL_SIZE,
        FIELD_Y + food.y * CELL_SIZE,
        CELL_SIZE,
        CELL_SIZE
    );

    // Змейка
    for (uint16_t i = 0; i < snakeLength; i++) {
        int px = FIELD_X + snake[i].x * CELL_SIZE;
        int py = FIELD_Y + snake[i].y * CELL_SIZE;

        if (i == 0) {
            // Голова
            u8g2.drawBox(px, py, CELL_SIZE, CELL_SIZE);

            u8g2.setDrawColor(0);
            u8g2.drawPixel(px + 1, py + 1);
            u8g2.setDrawColor(1);
        } else {
            // Тело
            u8g2.drawFrame(px, py, CELL_SIZE, CELL_SIZE);
        }
    }

    u8g2.sendBuffer();
}

// =====================================================
// GAME OVER SCREEN
// =====================================================

static void drawGameOver() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 29, 13, "GAME OVER");

    char scoreText[20];
    snprintf(scoreText, sizeof(scoreText), "SCORE: %u", score);

    drawMyString(u8g2, 32, 29, scoreText);

    drawMyString(u8g2, 5, 47, "OK - RESTART");
    drawMyString(u8g2, 5, 61, "UP+OK - EXIT");

    u8g2.sendBuffer();
}

// =====================================================
// INPUT
// =====================================================

static void handleSnakeInput() {
    Btn button = buttonsRead();

    switch (button) {
        case B_UP:
            if (direction != SNAKE_DOWN) {
                nextDirection = SNAKE_UP;
            }
            break;

        case B_DOWN:
            if (direction != SNAKE_UP) {
                nextDirection = SNAKE_DOWN;
            }
            break;

        case B_LEFT:
            if (direction != SNAKE_RIGHT) {
                nextDirection = SNAKE_LEFT;
            }
            break;

        case B_RIGHT:
            if (direction != SNAKE_LEFT) {
                nextDirection = SNAKE_RIGHT;
            }
            break;

        default:
            break;
    }
}

// =====================================================
// MOVEMENT
// =====================================================

static void moveSnake() {
    direction = nextDirection;

    SnakePoint newHead = snake[0];

    switch (direction) {
        case SNAKE_UP:
            newHead.y--;
            break;

        case SNAKE_DOWN:
            newHead.y++;
            break;

        case SNAKE_LEFT:
            newHead.x--;
            break;

        case SNAKE_RIGHT:
            newHead.x++;
            break;
    }

    // Столкновение со стеной
    if (newHead.x < 0 ||
        newHead.x >= GRID_W ||
        newHead.y < 0 ||
        newHead.y >= GRID_H) {
        gameOver = true;
        return;
    }

    bool ateFood =
        newHead.x == food.x &&
        newHead.y == food.y;

    // Проверяем столкновение с телом.
    // Если еду не съели, хвост освободит клетку.
    uint16_t checkLength = snakeLength;

    if (!ateFood && checkLength > 0) {
        checkLength--;
    }

    for (uint16_t i = 0; i < checkLength; i++) {
        if (snake[i].x == newHead.x &&
            snake[i].y == newHead.y) {
            gameOver = true;
            return;
        }
    }

    // Увеличение змейки
    if (ateFood && snakeLength < MAX_SNAKE) {
        snakeLength++;
        score += 10;
    }

    // Сдвигаем тело
    for (int i = snakeLength - 1; i > 0; i--) {
        snake[i] = snake[i - 1];
    }

    snake[0] = newHead;

    // Новая еда
    if (ateFood) {
        spawnFood();
    }
}

// =====================================================
// PUBLIC FUNCTIONS
// =====================================================

void snakeStart() {
    randomSeed(micros());

    gameRunning = true;

    resetSnake();
    drawSnake();
}

void snakeLoop() {
    if (!gameRunning) {
        return;
    }

    // Выход комбинацией UP + OK
    if (buttonsExitCombo()) {
        snakeStop();
        menuForceExit();
        return;
    }

    // Экран проигрыша
    if (gameOver) {
        drawGameOver();

        if (buttonsRead() == B_OK) {
            resetSnake();
            drawSnake();
        }

        return;
    }

    handleSnakeInput();

    unsigned long now = millis();

    if (now - lastMove >= MOVE_DELAY) {
        lastMove = now;

        moveSnake();

        if (!gameOver) {
            drawSnake();
        } else {
            drawGameOver();
        }
    }
}

void snakeStop() {
    gameRunning = false;
    gameOver = false;
    snakeLength = 0;
}