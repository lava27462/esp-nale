
#include <Arduino.h>
#include <LittleFS.h>
#include <U8g2lib.h>
#include <string.h>
#include <stdlib.h>

#include "tilkayo.h"
#include "buttons.h"
#include "menu.h"
#include "charmap.h"
#include "keyboardNumbers.h"
#include "tilkayo_pet.h"

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// =====================================================
// TILKAYO
// =====================================================

static const char* SAVE_PATH = "/tilkayo.dat";
static bool petCreated = false;
static bool fsReady = false;
static String petName = "";
static uint32_t totalMeals = 0;

enum TilkayoState : uint8_t {
    TILKAYO_FIRST_QUESTION,
    TILKAYO_NAME_SELECT,
    TILKAYO_CUSTOM_NAME,
    TILKAYO_HOME,
    TILKAYO_DIFFICULTY,
    TILKAYO_QUESTION,
    TILKAYO_ANSWER_KEYBOARD,
    TILKAYO_RESULT
};

static TilkayoState state = TILKAYO_FIRST_QUESTION;

static uint8_t questionCursor = 0;
static uint8_t nameCursor = 0;
static uint8_t difficultyCursor = 0;

static String customName = "";

static uint8_t keyboardX = 0;
static uint8_t keyboardY = 0;
static uint8_t keyboardLayout = 0;

static bool nameError = false;

static int32_t correctAnswer = 0;
static char currentExample[24] = "";

static bool answerCorrect = false;
static String enteredAnswer = "";

static uint8_t selectedDifficulty = 0;

// =====================================================
// ИМЕНА ПИТОМЦЕВ
// =====================================================

static const char* petNames[] = {
    "Пиздошлёп",
    "Говномёт",
    "Еблозавр",
    "Пиздоклюй",
    "Хуебублик",
    "Блядозавр",
    "Фембой",
    "Кошкомальчик",
    "Нарезанный",
    "Недокормленный",
    "СВОЁ ИМЯ"
};

static const uint8_t PET_NAMES_COUNT =
    sizeof(petNames) / sizeof(petNames[0]);

// =====================================================
// КЛАВИАТУРЫ ДЛЯ СОЗДАНИЯ ИМЕНИ
// =====================================================

static const char* const russianKeyboard[4][9] = {
    {"Й","Ц","У","К","Е","Н","Г","Ш","Щ"},
    {"З","Х","Ъ","Ф","Ы","В","А","П","Р"},
    {"О","Л","Д","Ж","Э","Я","Ч","С","М"},
    {"И","Т","Ь","Б","Ю","Ё","","",""}
};

static const char* const englishKeyboard[4][9] = {
    {"Q","W","E","R","T","Y","U","I","O"},
    {"P","A","S","D","F","G","H","J","K"},
    {"L","Z","X","C","V","B","N","M",""},
    {"","","","","","","","",""}
};

static const char* const symbolKeyboard[4][9] = {
    {"1","2","3","4","5","6","7","8","9"},
    {"0","-","_","=","+","(",")","[","]"},
    {".",",","!","?","@","#","$","%","&"},
    {"*","/","\\",":",";","'","\"","<",">"}
};

// =====================================================
// UTF-8 И ТЕКСТ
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

static void eraseLastUtf8(String& value) {
    if (!value.length()) return;

    int pos = value.length() - 1;

    while (pos > 0 && (((uint8_t)value[pos] & 0xC0) == 0x80)) {
        pos--;
    }

    value.remove(pos);
}

static void drawTilkayoText(
    int x,
    int y,
    const char* text,
    uint8_t color = 1
) {
    if (!text) return;

    int cursorX = x;

    for (int i = 0; text[i];) {
        uint8_t len = utf8CharBytes((uint8_t)text[i]);

        if (len > 3) len = 1;

        char symbol[4] = {0};

        for (uint8_t j = 0; j < len && text[i + j]; j++) {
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

static const char* getKeyboardKey(uint8_t y, uint8_t x) {
    if (y >= 4 || x >= 9) return "";

    if (keyboardLayout == 0) {
        return russianKeyboard[y][x];
    }

    if (keyboardLayout == 1) {
        return englishKeyboard[y][x];
    }

    return symbolKeyboard[y][x];
}

// =====================================================
// СОХРАНЕНИЕ
// =====================================================

static void savePet() {
    if (!fsReady) return;

    File f = LittleFS.open(SAVE_PATH, FILE_WRITE);

    if (!f) return;

    f.println("TILKAYO2");
    f.println(petName);
    f.println(totalMeals);

    f.close();
}

static bool loadPet() {
    if (!fsReady || !LittleFS.exists(SAVE_PATH)) {
        return false;
    }

    File f = LittleFS.open(SAVE_PATH, FILE_READ);

    if (!f) return false;

    String version = f.readStringUntil('\n');
    version.trim();

    if (version != "TILKAYO1" && version != "TILKAYO2") {
        f.close();
        return false;
    }

    petName = f.readStringUntil('\n');
    petName.trim();

    if (version == "TILKAYO1") {
        f.readStringUntil('\n');
        f.readStringUntil('\n');

        totalMeals =
            (uint32_t)f.readStringUntil('\n').toInt();
    } else {
        totalMeals =
            (uint32_t)f.readStringUntil('\n').toInt();
    }

    f.close();

    return petName.length() > 0;
}

// Старые вызовы оставлены для совместимости.
void tilkayoOnCalcSuccess() {}
void tilkayoOnIRSuccess() {}

// =====================================================
// ПЕРВЫЙ ЗАПУСК
// =====================================================

static void drawFirstQuestion() {
    u8g2.clearBuffer();

    drawTilkayoText(2, 10, "ТИЛКАЙО");
    drawTilkayoText(2, 25, "Завести питомца?");

    if (questionCursor == 0) {
        u8g2.drawBox(10, 34, 45, 13);
    }

    drawTilkayoText(
        19, 44, "ДА",
        questionCursor == 0 ? 0 : 1
    );

    if (questionCursor == 1) {
        u8g2.drawBox(70, 34, 45, 13);
    }

    drawTilkayoText(
        82, 44, "НЕТ",
        questionCursor == 1 ? 0 : 1
    );

    drawTilkayoText(2, 62, "UP/DOWN OK");

    u8g2.sendBuffer();
}

// =====================================================
// ВЫБОР ИМЕНИ
// =====================================================

static void drawNameSelect() {
    u8g2.clearBuffer();

    drawTilkayoText(2, 10, "ВЫБЕРИТЕ ИМЯ");

    const uint8_t visible = 4;

    uint8_t first =
        nameCursor >= visible
        ? nameCursor - visible + 1
        : 0;

    for (uint8_t i = 0; i < visible; i++) {
        uint8_t index = first + i;

        if (index >= PET_NAMES_COUNT) break;

        int y = 23 + i * 10;

        if (index == nameCursor) {
            u8g2.drawBox(1, y - 8, 126, 10);
        }

        drawTilkayoText(
            5,
            y,
            petNames[index],
            index == nameCursor ? 0 : 1
        );
    }

    drawTilkayoText(2, 62, "UP/DOWN OK");

    u8g2.sendBuffer();
}

// =====================================================
// КЛАВИАТУРА ИМЕНИ
// =====================================================

static void drawCustomKeyboard() {
    u8g2.clearBuffer();

    drawTilkayoText(2, 8, "ВВЕДИТЕ ИМЯ");

    u8g2.drawFrame(1, 10, 126, 10);

    String shown = customName;

    while (utf8Count(shown) > 20) {
        uint8_t len = utf8CharBytes((uint8_t)shown[0]);
        shown.remove(0, len);
    }

    drawTilkayoText(3, 18, shown.c_str());

    const uint8_t cellW = 14;
    const uint8_t cellH = 8;

    for (uint8_t y = 0; y < 4; y++) {
        for (uint8_t x = 0; x < 9; x++) {
            int px = x * cellW + 1;
            int py = 21 + y * cellH;

            const char* key = getKeyboardKey(y, x);

            if (!key[0]) continue;

            bool selected =
                keyboardY == y && keyboardX == x;

            if (selected) {
                u8g2.drawBox(px, py, 13, 8);
            }

            drawTilkayoText(
                px + 4,
                py + 7,
                key,
                selected ? 0 : 1
            );
        }
    }

    const uint8_t buttonX[5] = {1, 23, 45, 77, 99};
    const uint8_t buttonW[5] = {22, 22, 32, 22, 27};

    const char* labels[5];

    labels[0] =
        keyboardLayout == 0
        ? "РУС"
        : (keyboardLayout == 1 ? "ENG" : "ABC");

    labels[1] = "123";
    labels[2] = "ПРБ";
    labels[3] = "DEL";
    labels[4] = "OK";

    for (uint8_t i = 0; i < 5; i++) {
        bool selected =
            keyboardY == 4 && keyboardX == i;

        if (selected) {
            u8g2.drawBox(buttonX[i], 54, buttonW[i], 10);
        } else {
            u8g2.drawFrame(buttonX[i], 54, buttonW[i], 10);
        }

        int textWidth = utf8Count(String(labels[i])) * 6;

        int textX =
            buttonX[i] +
            ((int)buttonW[i] - textWidth) / 2;

        drawTilkayoText(
            textX,
            62,
            labels[i],
            selected ? 0 : 1
        );
    }

    if (nameError) {
        u8g2.drawFrame(90, 1, 36, 8);
        drawTilkayoText(94, 8, "ОШИБКА");
    }

    u8g2.sendBuffer();
}

// =====================================================
// ПИТОМЕЦ
// =====================================================

static void drawPet() {
    u8g2.clearBuffer();

    drawTilkayoText(2, 9, petName.c_str());

    u8g2.drawXBMP(1, 8, 56, 56, tilkayoPetBitmap);

    u8g2.drawFrame(63, 23, 63, 22);

    drawTilkayoText(68, 37, "ЕДА:");

    String food = String(totalMeals);

    drawTilkayoText(98, 37, food.c_str());

    drawTilkayoText(66, 58, "OK - КОРМИТЬ");

    u8g2.sendBuffer();
}

// =====================================================
// СЛОЖНОСТЬ
// =====================================================

static void drawDifficulty() {
    u8g2.clearBuffer();

    drawTilkayoText(2, 9, "ЧЕМ КОРМИМ?");

    const char* items[4] = {
        "ЛЕГКИЙ",
        "СРЕДНИЙ",
        "СЛОЖНЫЙ",
        "НАЗАД"
    };

    for (uint8_t i = 0; i < 4; i++) {
        int y = 22 + i * 11;

        if (i == difficultyCursor) {
            u8g2.drawBox(2, y - 8, 124, 10);
        }

        drawTilkayoText(
            8,
            y,
            items[i],
            i == difficultyCursor ? 0 : 1
        );
    }

    u8g2.sendBuffer();
}

// =====================================================
// ГЕНЕРАЦИЯ ПРИМЕРОВ
// =====================================================

static void makeExample() {
    int32_t a = 0;
    int32_t b = 0;

    char op = '+';

    if (selectedDifficulty == 0) {
        a = random(0, 11);
        b = random(0, 11);

        if (random(0, 2) == 0) {
            op = '+';
            correctAnswer = a + b;
        } else {
            op = '-';

            if (b > a) {
                int32_t t = a;
                a = b;
                b = t;
            }

            correctAnswer = a - b;
        }
    }

    else if (selectedDifficulty == 1) {
        a = random(10, 51);
        b = random(2, 31);

        uint8_t mode = random(0, 3);

        if (mode == 0) {
            op = '+';
            correctAnswer = a + b;
        }

        else if (mode == 1) {
            op = '-';

            if (b > a) {
                int32_t t = a;
                a = b;
                b = t;
            }

            correctAnswer = a - b;
        }

        else {
            op = '*';

            a = random(2, 10);
            b = random(2, 10);

            correctAnswer = a * b;
        }
    }

    else {
        uint8_t mode = random(0, 4);

        if (mode == 0) {
            a = random(30, 100);
            b = random(10, 70);

            op = '+';
            correctAnswer = a + b;
        }

        else if (mode == 1) {
            a = random(30, 100);
            b = random(2, a + 1);

            op = '-';
            correctAnswer = a - b;
        }

        else if (mode == 2) {
            a = random(6, 13);
            b = random(6, 13);

            op = '*';
            correctAnswer = a * b;
        }

        else {
            b = random(2, 13);
            correctAnswer = random(2, 13);

            a = b * correctAnswer;
            op = '/';
        }
    }

    snprintf(
        currentExample,
        sizeof(currentExample),
        "%ld %c %ld = ?",
        (long)a,
        op,
        (long)b
    );
}

// =====================================================
// ВОПРОС
// =====================================================

static void drawQuestion() {
    u8g2.clearBuffer();

    drawTilkayoText(2, 10, "РЕШИ ПРИМЕР");

    u8g2.drawFrame(4, 18, 120, 22);

    int width = (int)strlen(currentExample) * 6;
    int x = (128 - width) / 2;

    drawTilkayoText(x, 32, currentExample);

    drawTilkayoText(2, 53, "OK - ВВЕСТИ ОТВЕТ");
    drawTilkayoText(2, 63, "LEFT - НАЗАД");

    u8g2.sendBuffer();
}

// =====================================================
// РЕЗУЛЬТАТ
// =====================================================

static void drawResult() {
    u8g2.clearBuffer();

    if (answerCorrect) {
        drawTilkayoText(2, 13, "ПРАВИЛЬНО!");
        drawTilkayoText(2, 29, "+1 ЕДА ДЛЯ ПИТОМЦА");
    } else {
        drawTilkayoText(2, 13, "НЕПРАВИЛЬНО");
        drawTilkayoText(2, 29, "ОТВЕТ:");

        drawTilkayoText(
            44,
            29,
            String(correctAnswer).c_str()
        );
    }

    drawTilkayoText(2, 48, "ЕДА:");

    drawTilkayoText(
        32,
        48,
        String(totalMeals).c_str()
    );

    drawTilkayoText(2, 63, "OK - ДАЛЬШЕ");

    u8g2.sendBuffer();
}

// =====================================================
// СОЗДАНИЕ ПИТОМЦА
// =====================================================

static void createPet(const String& name) {
    petName = name;

    petCreated = true;
    totalMeals = 0;

    savePet();

    state = TILKAYO_HOME;
}

// =====================================================
// ЗАПУСК
// =====================================================

void tilkayoStart() {
    fsReady = LittleFS.begin(false);

    petCreated = loadPet();

    if (petCreated) {
        state = TILKAYO_HOME;
    } else {
        state = TILKAYO_FIRST_QUESTION;
    }

    questionCursor = 0;
    nameCursor = 0;
    difficultyCursor = 0;

    customName = "";

    keyboardX = 0;
    keyboardY = 0;
    keyboardLayout = 0;

    nameError = false;
    enteredAnswer = "";

    randomSeed((uint32_t)micros());
}

// =====================================================
// ВЫБОР ИМЕНИ
// =====================================================

static void nameSelectLoop(Btn b) {
    if (b == B_UP && nameCursor > 0) {
        nameCursor--;
    }

    else if (b == B_DOWN && nameCursor + 1 < PET_NAMES_COUNT) {
        nameCursor++;
    }

    else if (b == B_LEFT) {
        state = TILKAYO_FIRST_QUESTION;
    }

    else if (b == B_OK) {
        if (nameCursor == PET_NAMES_COUNT - 1) {
            state = TILKAYO_CUSTOM_NAME;

            customName = "";

            keyboardX = 0;
            keyboardY = 0;
            keyboardLayout = 0;

            nameError = false;
        } else {
            createPet(petNames[nameCursor]);
        }
    }

    drawNameSelect();
}

// =====================================================
// ДЕЙСТВИЯ КЛАВИАТУРЫ ИМЕНИ
// =====================================================

static void keyboardAction() {
    if (keyboardY == 4) {
        switch (keyboardX) {
            case 0:
                keyboardLayout =
                    keyboardLayout == 0 ? 1 : 0;
                break;

            case 1:
                keyboardLayout =
                    keyboardLayout == 2 ? 0 : 2;
                break;

            case 2:
                if (utf8Count(customName) < 12) {
                    customName += ' ';
                }

                nameError = false;
                break;

            case 3:
                eraseLastUtf8(customName);
                nameError = false;
                break;

            case 4:
                if (customName.length() > 0) {
                    createPet(customName);
                } else {
                    nameError = true;
                }
                break;
        }

        return;
    }

    const char* key =
        getKeyboardKey(keyboardY, keyboardX);

    if (!key[0]) return;

    if (utf8Count(customName) < 12) {
        customName += key;
        nameError = false;
    }
}

// =====================================================
// КЛАВИАТУРА ИМЕНИ LOOP
// =====================================================

static void customKeyboardLoop(Btn b) {
    if (b == B_LEFT) {
        if (keyboardX > 0) {
            keyboardX--;
        }
    }

    else if (b == B_RIGHT) {
        if (keyboardY == 4) {
            if (keyboardX < 4) {
                keyboardX++;
            }
        } else if (keyboardX < 8) {
            keyboardX++;
        }
    }

    else if (b == B_UP) {
        if (keyboardY == 4) {
            keyboardY = 3;

            keyboardX =
                min((uint8_t)(keyboardX * 2), (uint8_t)8);
        } else if (keyboardY > 0) {
            keyboardY--;
        }
    }

    else if (b == B_DOWN) {
        if (keyboardY < 3) {
            keyboardY++;
        } else {
            keyboardY = 4;
            keyboardX = 0;
        }
    }

    else if (b == B_OK) {
        keyboardAction();
    }

    drawCustomKeyboard();
}

// =====================================================
// ПРОВЕРКА ОТВЕТА
// =====================================================

static bool parseAnswer(const String& value, int32_t& result) {
    String s = value;
    s.trim();

    if (s.length() == 0 || s.length() > 9) {
        return false;
    }

    for (uint16_t i = 0; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
    }

    result = (int32_t)s.toInt();

    return true;
}

// =====================================================
// ОТКРЫТЬ ЧИСЛОВУЮ КЛАВИАТУРУ
// =====================================================

static void startAnswerKeyboard() {
    keyboardNumbersOpen(enteredAnswer);

    state = TILKAYO_ANSWER_KEYBOARD;
}

// =====================================================
// ОБРАБОТКА ЧИСЛОВОЙ КЛАВИАТУРЫ
// =====================================================

static void answerKeyboardLoop() {
    KeyboardNumbersResult result = keyboardNumbersLoop();

    if (result == KEYNUM_ACTIVE) {
        return;
    }

    if (result == KEYNUM_CANCELLED) {
        enteredAnswer = keyboardNumbersGetText();

        keyboardNumbersClose();

        state = TILKAYO_QUESTION;

        drawQuestion();

        return;
    }

    if (result == KEYNUM_DONE) {
        enteredAnswer = keyboardNumbersGetText();

        keyboardNumbersClose();

        int32_t value = 0;

        answerCorrect =
            parseAnswer(enteredAnswer, value) &&
            value == correctAnswer;

        if (answerCorrect) {
            totalMeals++;
            savePet();
        }

        state = TILKAYO_RESULT;

        drawResult();
    }
}

// =====================================================
// ОСНОВНОЙ LOOP
// =====================================================

void tilkayoLoop() {
    // Числовая клавиатура сама обрабатывает кнопки
    // и комбинацию выхода UP + OK.
    if (state == TILKAYO_ANSWER_KEYBOARD) {
        answerKeyboardLoop();
        return;
    }

    // Выход из самого TILKAYO
    if (buttonsExitCombo()) {
        tilkayoStop();
        menuForceExit();
        return;
    }

    Btn b = buttonsRead();

    // -------------------------------------
    // ПЕРВЫЙ ЗАПУСК
    // -------------------------------------

    if (state == TILKAYO_FIRST_QUESTION) {
        if (b == B_UP || b == B_DOWN) {
            questionCursor =
                questionCursor == 0 ? 1 : 0;
        }

        else if (b == B_OK) {
            if (questionCursor == 0) {
                state = TILKAYO_NAME_SELECT;
                drawNameSelect();
            } else {
                tilkayoStop();
                menuForceExit();
                return;
            }
        }

        drawFirstQuestion();

        return;
    }

    // -------------------------------------
    // ВЫБОР ИМЕНИ
    // -------------------------------------

    if (state == TILKAYO_NAME_SELECT) {
        nameSelectLoop(b);
        return;
    }

    // -------------------------------------
    // СОЗДАНИЕ СВОЕГО ИМЕНИ
    // -------------------------------------

    if (state == TILKAYO_CUSTOM_NAME) {
        customKeyboardLoop(b);
        return;
    }

    // -------------------------------------
    // ГЛАВНЫЙ ЭКРАН
    // -------------------------------------

    if (state == TILKAYO_HOME) {
        if (b == B_LEFT) {
            tilkayoStop();
            menuForceExit();
            return;
        }

        if (b == B_OK) {
            difficultyCursor = 0;
            state = TILKAYO_DIFFICULTY;

            drawDifficulty();

            return;
        }

        drawPet();

        return;
    }

    // -------------------------------------
    // ВЫБОР СЛОЖНОСТИ
    // -------------------------------------

    if (state == TILKAYO_DIFFICULTY) {
        if (b == B_UP && difficultyCursor > 0) {
            difficultyCursor--;
        }

        else if (b == B_DOWN && difficultyCursor < 3) {
            difficultyCursor++;
        }

        else if (b == B_LEFT) {
            state = TILKAYO_HOME;
            drawPet();
            return;
        }

        else if (b == B_OK) {
            if (difficultyCursor == 3) {
                state = TILKAYO_HOME;
                drawPet();
                return;
            }

            selectedDifficulty = difficultyCursor;

            makeExample();

            state = TILKAYO_QUESTION;

            drawQuestion();

            return;
        }

        drawDifficulty();

        return;
    }

    // -------------------------------------
    // ВОПРОС
    // -------------------------------------

    if (state == TILKAYO_QUESTION) {
        if (b == B_LEFT) {
            state = TILKAYO_DIFFICULTY;
            drawDifficulty();
            return;
        }

        if (b == B_OK) {
            startAnswerKeyboard();
            return;
        }

        drawQuestion();

        return;
    }

    // -------------------------------------
    // РЕЗУЛЬТАТ
    // -------------------------------------

    if (state == TILKAYO_RESULT) {
        if (b == B_OK) {
            makeExample();

            state = TILKAYO_QUESTION;

            drawQuestion();

            return;
        }

        else if (b == B_LEFT) {
            state = TILKAYO_DIFFICULTY;

            drawDifficulty();

            return;
        }

        drawResult();

        return;
    }
}

// =====================================================
// STOP
// =====================================================

void tilkayoStop() {
    if (state == TILKAYO_ANSWER_KEYBOARD) {
        keyboardNumbersClose();
    }

    if (fsReady) {
        savePet();

        LittleFS.end();

        fsReady = false;
    }
}

// =====================================================
// СОСТОЯНИЕ ПИТОМЦА
// =====================================================

bool tilkayoIsCreated() {
    return petCreated;
}
