
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <LittleFS.h>
#include <FS.h>
#include <U8g2lib.h>
#include <string.h>
#include <stdlib.h>

#include "games.h"
#include "ir_tx.h"
#include "apps.h"
#include "config.h"
#include "buttons.h"
#include "menu.h"
#include "tilkayo.h"
#include "ir_codes_embedded.h"
#include <stddef.h>

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

extern const EmbeddedIRCode TVPower_codes[]; extern const size_t TVPower_code_count;
extern const EmbeddedIRCode TVVolPlus_codes[]; extern const size_t TVVolPlus_code_count;
extern const EmbeddedIRCode TVVolMinus_codes[]; extern const size_t TVVolMinus_code_count;
extern const EmbeddedIRCode TVChPlus_codes[]; extern const size_t TVChPlus_code_count;
extern const EmbeddedIRCode TVChMinus_codes[]; extern const size_t TVChMinus_code_count;
extern const EmbeddedIRCode ProjPower_codes[]; extern const size_t ProjPower_code_count;

// =====================================================
// FILE MANAGER
// =====================================================

static bool usingLittleFS = false;
static bool fsMounted = false;
static bool storageSelectActive = false;
static bool storageError = false;

static uint8_t storageCursor = 0;
static App storageApp;
static String currentPath = "/";

static const uint16_t MAX_ENTRIES = 120;
static const uint8_t VISIBLE_ROWS = 5;
static const uint8_t MAX_LINES = 80;

static String fileNames[MAX_ENTRIES];
static bool isDir[MAX_ENTRIES];

static uint16_t fileCount = 0;
static uint16_t fileCursor = 0;
static uint16_t fileScroll = 0;
static uint8_t activeFileFilter = 0;

// Удаление файла долгим удержанием OK
static bool okPressPending = false;
static bool okLongPressTriggered = false;
static uint32_t okPressStarted = 0;
static const uint32_t OK_DELETE_HOLD_MS = 800;

static bool deleteConfirmActive = false;
static bool deleteWaitRelease = false;
static bool deleteConfirmYes = true;
static String deleteTargetPath = "";
static String deleteTargetName = "";
static bool deleteTargetIsDir = false;
static String deleteNotice = "";
static uint32_t deleteNoticeUntil = 0;

static String textLines[MAX_LINES];
static uint8_t textLineCount = 0;
static uint8_t textViewTop = 0;

static String currentFile = "";

static uint8_t sdState = 0;
static uint8_t txState = 0;
static uint8_t audioState = 0;

// =====================================================
// IR MENU STATE
// =====================================================

// 0 = главное ИК-меню
// 1 = категории готовых вариантов
// 2 = просмотр файлов
// 3 = список действий файла

static uint8_t txMenuCursor = 0;
static uint8_t txCategoryCursor = 0;

static bool txManualBrowse = false;
static String txBrowseRoot = "/";
static String txSelectedFile = "";

static uint16_t txActionCount = 0;
static uint16_t txActionCursor = 0;
static uint16_t txActionScroll = 0;

static String txNotice = "";
static uint32_t txNoticeUntil = 0;
static uint8_t txCommandCursor = 0;
static uint16_t txModelCursor = 0, txModelScroll = 0;
static const EmbeddedIRCode* txCurrentCodes = nullptr;
static size_t txCurrentCodeCount = 0;
static bool txProjectorMode = false;

// =====================================================
// INFO APP
// =====================================================

static uint8_t infoState = 0;
static uint8_t infoCursor = 0;
static uint8_t tilkayoScroll = 0;

static const char* tilkayoText[] = {
    "Виртуальный питомец.",
    "Психологическая",
    "стабильность не",
    "гарантируется.",
    "",
    "Характер:",
    "неизвестен даже",
    "разработчику.",
    "",
    "Любимое занятие:",
    "портить LittleFS."
};

static const uint8_t TILKAYO_LINE_COUNT =
    sizeof(tilkayoText) / sizeof(tilkayoText[0]);

static const uint8_t TILKAYO_VISIBLE_LINES = 4;

static void infoDraw() {
    u8g2.clearBuffer();

    if (infoState == 0) {
        drawMyString(u8g2, 2, 10, "О ESP-NALE");

        if (infoCursor == 0) {
            u8g2.drawBox(1, 20, 126, 12);
        }

        drawMyString(
            u8g2, 3, 29,
            "Кем создан проект",
            infoCursor == 0 ? 0 : 1
        );

        if (infoCursor == 1) {
            u8g2.drawBox(1, 34, 126, 12);
        }

        drawMyString(
            u8g2, 3, 43,
            "О тилкайо",
            infoCursor == 1 ? 0 : 1
        );
    }
    else if (infoState == 1) {
        drawMyString(u8g2, 2, 10, "Авторы проекта");

        drawMyString(u8g2, 2, 25, "DeepSeek: 35%");
        u8g2.drawStr(2, 37, "@esp_milar: 6%");
        drawMyString(u8g2, 2, 49, "ChatGPT: 54%");
        drawMyString(u8g2, 2, 62, "Claude: 5%");
    }
    else if (infoState == 2) {
        drawMyString(u8g2, 2, 10, "О тилкайо");

        for (uint8_t i = 0; i < TILKAYO_VISIBLE_LINES; i++) {
            uint8_t index = tilkayoScroll + i;

            if (index >= TILKAYO_LINE_COUNT) {
                break;
            }

            drawMyString(
                u8g2,
                2,
                23 + i * 10,
                tilkayoText[index]
            );
        }

        drawMyString(u8g2, 2, 62, "UP/DOWN-листать");
    }

    u8g2.sendBuffer();
}

// =====================================================
// FILE SYSTEM
// =====================================================


static void closeFileSystem();

static bool mountFileSystem(bool useLittleFS) {
    if (fsMounted) {
        closeFileSystem();
    }

    // ==========================================
    // LITTLEFS
    // ==========================================

    if (useLittleFS) {
        if (!LittleFS.begin(true)) {
            return false;
        }

        usingLittleFS = true;
        fsMounted = true;

        irSetStorage(true);

        return true;
    }

    // ==========================================
    // SD CARD
    // ==========================================

    SPI.end();
    delay(50);

    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    delay(100);

    if (!SD.begin(SD_CS, SPI, 400000)) {
        SD.end();
        SPI.end();
        return false;
    }

    uint8_t cardType = SD.cardType();

    if (cardType == CARD_NONE) {
        SD.end();
        SPI.end();
        return false;
    }

    usingLittleFS = false;
    fsMounted = true;

    irSetStorage(false);

    return true;
}

static FS* getFS() {
    if (usingLittleFS) {
        return &LittleFS;
    }

    return &SD;
}

static void closeFileSystem() {
    if (!fsMounted) {
        return;
    }

    if (usingLittleFS) {
        LittleFS.end();
    } else {
        SD.end();
        SPI.end();
    }

    fsMounted = false;
    delay(50);
}


// =====================================================
// STORAGE PICKER
// =====================================================

static void drawStoragePicker() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 10, "Выбор накопителя");

    if (storageCursor == 0) {
        u8g2.drawBox(1, 17, 126, 14);
    }

    drawMyString(
        u8g2, 4, 27, "SD Карта",
        storageCursor == 0 ? 0 : 1
    );

    if (storageCursor == 1) {
        u8g2.drawBox(1, 33, 126, 14);
    }

    drawMyString(
        u8g2, 4, 43, "LittleFS",
        storageCursor == 1 ? 0 : 1
    );

    if (storageError) {
        drawMyString(u8g2, 2, 57, "Ошибка накопителя");
    } else {
        drawMyString(u8g2, 2, 62, "UP/DOWN выбор  OK");
    }

    u8g2.sendBuffer();
}

// =====================================================
// HELPERS
// =====================================================

static String getFileName(String name) {
    int slash = name.lastIndexOf('/');

    if (slash >= 0) {
        name = name.substring(slash + 1);
    }

    return name;
}

static bool endsWithIgnoreCase(String name, const char* ext) {
    name.toLowerCase();

    String extension = ext;
    extension.toLowerCase();

    return name.endsWith(extension);
}

static String makePath(const String& name) {
    if (currentPath == "/") {
        return "/" + name;
    }

    return currentPath + name;
}

// =====================================================
// FILE NAME DISPLAY
// =====================================================

static uint8_t utf8CharBytes(uint8_t c) {
    if ((c & 0x80) == 0) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;

    return 1;
}

static String fitFileName(const String& name, int maxWidth) {
    if (u8g2.getUTF8Width(name.c_str()) <= maxWidth) {
        return name;
    }

    String suffix = "";
    int dot = name.lastIndexOf('.');

    if (dot > 0 && name.length() - dot <= 10) {
        suffix = name.substring(dot);
    }

    const String dots = "...";

    int available = maxWidth
                  - u8g2.getUTF8Width(dots.c_str())
                  - u8g2.getUTF8Width(suffix.c_str());

    if (available < 0) {
        suffix = "";
        available = maxWidth - u8g2.getUTF8Width(dots.c_str());
    }

    String result = "";
    int pos = 0;

    while (pos < name.length()) {
        uint8_t count = utf8CharBytes((uint8_t)name[pos]);

        if (pos + count > name.length()) {
            break;
        }

        String next = result + name.substring(pos, pos + count);

        if (u8g2.getUTF8Width(next.c_str()) > available) {
            break;
        }

        result = next;
        pos += count;
    }

    return result + dots + suffix;
}

// =====================================================
// DELETE FILE BY LONG OK PRESS
// =====================================================

static void refreshFileList(uint8_t filter);

static void drawDeleteConfirm() {
    u8g2.clearBuffer();

    drawMyString(
        u8g2, 2, 10,
        deleteTargetIsDir ? "Удалить папку?" : "Удалить файл?"
    );

    String shownName = fitFileName(deleteTargetName, 122);
    drawMyString(u8g2, 2, 25, shownName.c_str());

    if (deleteConfirmYes) {
        u8g2.drawBox(1, 34, 60, 14);
    } else {
        u8g2.drawBox(66, 34, 60, 14);
    }

    drawMyString(u8g2, 15, 44, "ДА", deleteConfirmYes ? 0 : 1);
    drawMyString(u8g2, 83, 44, "НЕТ", deleteConfirmYes ? 1 : 0);

    drawMyString(u8g2, 2, 62, "СТРЕЛКИ-выбор OK");
    u8g2.sendBuffer();
}

static bool updateOkHold(Btn b) {
    if (deleteConfirmActive) {
        return false;
    }

    if (b == B_OK && !okPressPending) {
        okPressPending = true;
        okLongPressTriggered = false;
        okPressStarted = millis();
    }

    if (!okPressPending) {
        return false;
    }

    if (buttonsHeld(B_OK)) {
        if (!okLongPressTriggered &&
            millis() - okPressStarted >= OK_DELETE_HOLD_MS) {

            okLongPressTriggered = true;
            okPressPending = false;

            if (fileCount > 0 &&
                fileCursor < fileCount &&
                fileNames[fileCursor] != "..") {

                deleteTargetName = fileNames[fileCursor];
                deleteTargetPath = makePath(deleteTargetName);
                deleteTargetIsDir = isDir[fileCursor];
                deleteConfirmYes = true;
                deleteConfirmActive = true;
                deleteWaitRelease = true;
            }
        }

        return false;
    }

    if (!okLongPressTriggered) {
        okPressPending = false;
        return true;
    }

    okPressPending = false;
    okLongPressTriggered = false;

    return false;
}

// =====================================================
// RECURSIVE DELETE
// =====================================================

static bool deletePathRecursive(FS* fs, const String& path) {
    if (!fs || path.length() == 0 || path == "/" || path == "..") {
        return false;
    }

    File entry = fs->open(path);

    if (!entry) {
        return false;
    }

    if (!entry.isDirectory()) {
        entry.close();
        return fs->remove(path.c_str());
    }

    entry.close();

    while (true) {
        File dir = fs->open(path);

        if (!dir || !dir.isDirectory()) {
            if (dir) dir.close();
            return false;
        }

        File child = dir.openNextFile();

        if (!child) {
            dir.close();
            break;
        }

        String childName = getFileName(String(child.name()));

        child.close();
        dir.close();

        if (childName.length() == 0 ||
            childName == "." ||
            childName == "..") {
            return false;
        }

        String childPath = path;

        if (!childPath.endsWith("/")) {
            childPath += "/";
        }

        childPath += childName;

        if (!deletePathRecursive(fs, childPath)) {
            return false;
        }
    }

    return fs->rmdir(path.c_str());
}

static void handleDeleteConfirm(Btn b) {
    if (deleteWaitRelease) {
        if (!buttonsHeld(B_OK)) {
            deleteWaitRelease = false;
        }

        return;
    }

    if (b == B_UP || b == B_DOWN ||
        b == B_LEFT || b == B_RIGHT) {

        deleteConfirmYes = !deleteConfirmYes;
    }
    else if (b == B_OK) {
        if (deleteConfirmYes) {
            FS* fs = getFS();

            if (fs && deletePathRecursive(fs, deleteTargetPath)) {
                deleteNotice = deleteTargetIsDir
                    ? "Папка удалена"
                    : "Файл удалён";

                refreshFileList(activeFileFilter);

                if (fileCount == 0) {
                    fileCursor = 0;
                    fileScroll = 0;
                }
                else if (fileCursor >= fileCount) {
                    fileCursor = fileCount - 1;
                }

                if (fileCursor < fileScroll) {
                    fileScroll = fileCursor;
                }
            }
            else {
                deleteNotice = "Ошибка удаления";
            }

            deleteNoticeUntil = millis() + 1800;
        }

        deleteConfirmActive = false;
        deleteTargetPath = "";
        deleteTargetName = "";
        deleteTargetIsDir = false;
    }
}

static void drawDeleteNoticeIfNeeded() {
    if (deleteNotice.length() &&
        (int32_t)(deleteNoticeUntil - millis()) > 0) {

        u8g2.drawBox(0, 51, 128, 13);
        drawMyString(u8g2, 2, 61, deleteNotice.c_str(), 0);
    }
    else {
        deleteNotice = "";
    }
}

// =====================================================
// REFRESH FILE LIST
// FILTER:
// 0 = ALL
// 1 = MP3
// 2 = IR
// =====================================================

static void refreshFileList(uint8_t filter) {
    activeFileFilter = filter;
    fileCount = 0;

    if (currentPath != "/" && fileCount < MAX_ENTRIES) {
        fileNames[fileCount] = "..";
        isDir[fileCount] = true;
        fileCount++;
    }

    FS* fs = getFS();

    if (!fs) {
        return;
    }

    File dir = fs->open(currentPath);

    if (!dir || !dir.isDirectory()) {
        if (dir) dir.close();
        return;
    }

    File f = dir.openNextFile();

    while (f && fileCount < MAX_ENTRIES) {
        String name = getFileName(String(f.name()));

        bool folder = f.isDirectory();
        bool add = false;

        if (folder) {
            add = true;
        }
        else if (filter == 0) {
            add = true;
        }
        else if (filter == 1 &&
                 endsWithIgnoreCase(name, ".mp3")) {
            add = true;
        }
        else if (filter == 2 &&
                 endsWithIgnoreCase(name, ".ir")) {
            add = true;
        }

        if (add && name.length() && name[0] != '.') {
            fileNames[fileCount] = name;
            isDir[fileCount] = folder;
            fileCount++;
        }

        f.close();
        f = dir.openNextFile();
    }

    dir.close();

    fileCursor = 0;
    fileScroll = 0;
}

static void prepareFileListForApp(App a) {
    currentPath = "/";

    if (a == APP_SD) {
        sdState = 0;
        refreshFileList(0);
    }
    else if (a == APP_TX) {
        txState = 0;
        txMenuCursor = 0;
        txCategoryCursor = 0;
        txManualBrowse = false;
        txBrowseRoot = "/";
        txSelectedFile = "";
        txActionCount = 0;
        txActionCursor = 0;
        txActionScroll = 0;
        txCommandCursor = txModelCursor = txModelScroll = 0;
        txCurrentCodes = nullptr; txCurrentCodeCount = 0; txProjectorMode = false;
        txNotice = "";
    }
    else if (a == APP_AUDIO) {
        audioState = 0;
        refreshFileList(1);
    }
}

// =====================================================
// ENTER FOLDER
// =====================================================

static void enterSelectedFolder() {
    if (fileCount == 0 || fileCursor >= fileCount) {
        return;
    }

    String name = fileNames[fileCursor];

    if (name == "..") {
        if (currentPath != "/") {
            currentPath.remove(currentPath.length() - 1);

            int slash = currentPath.lastIndexOf('/');

            if (slash <= 0) {
                currentPath = "/";
            }
            else {
                currentPath = currentPath.substring(0, slash + 1);
            }

            refreshFileList(activeFileFilter);
        }

        return;
    }

    String newPath = makePath(name) + "/";

    FS* fs = getFS();
    File test = fs->open(newPath);

    if (test && test.isDirectory()) {
        currentPath = newPath;
        test.close();
        refreshFileList(activeFileFilter);
    }
    else {
        if (test) {
            test.close();
        }
    }
}

// =====================================================
// NAVIGATION
// =====================================================

static void handleListNav(Btn b) {
    if (b == B_DOWN && fileCursor + 1 < fileCount) {
        fileCursor++;

        if (fileCursor >= fileScroll + VISIBLE_ROWS) {
            fileScroll = fileCursor - VISIBLE_ROWS + 1;
        }
    }

    if (b == B_UP && fileCursor > 0) {
        fileCursor--;

        if (fileCursor < fileScroll) {
            fileScroll = fileCursor;
        }
    }
}

// =====================================================
// DRAW FILE LIST
// =====================================================

static void drawFileList(const char* title, const char* footer) {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 10, title);

    if (fileCount == 0) {
        drawMyString(u8g2, 2, 35, "Пусто");
        drawMyString(u8g2, 2, 62, footer);

        u8g2.sendBuffer();
        return;
    }

    u8g2.drawFrame(0, 14, 128, 38);

    for (uint8_t i = 0; i < VISIBLE_ROWS; i++) {
        uint16_t idx = fileScroll + i;

        if (idx >= fileCount) {
            break;
        }

        int y = 23 + i * 7;

        if (idx == fileCursor) {
            u8g2.drawBox(1, y - 6, 126, 7);
        }

        String prefix = isDir[idx] ? "D " : "";

        int maxWidth =
            124 - u8g2.getUTF8Width(prefix.c_str());

        String line =
            prefix + fitFileName(fileNames[idx], maxWidth);

        drawMyString(
            u8g2,
            2,
            y,
            line.c_str(),
            idx == fileCursor ? 0 : 1
        );
    }

    drawMyString(u8g2, 2, 62, footer);
    u8g2.sendBuffer();
}

// =====================================================
// IR MENU DRAW
// =====================================================

static void drawTxSimpleMenu(
    const char* title,
    const char* const* items,
    uint8_t count,
    uint8_t cursor,
    const char* footer
) {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 10, title);

    for (uint8_t i = 0; i < count; i++) {
        int y = 23 + i * 11;

        if (i == cursor) {
            u8g2.drawBox(1, y - 8, 126, 11);
        }

        drawMyString(
            u8g2,
            4,
            y,
            items[i],
            i == cursor ? 0 : 1
        );
    }

    drawMyString(u8g2, 2, 62, footer);
    u8g2.sendBuffer();
}

static void drawTxMainMenu() {
    static const char* items[] = {
        "Готовые варианты",
        "Выбор файла",
        "Назад"
    };

    drawTxSimpleMenu(
        "ИК-ПЕРЕДАТЧИК",
        items,
        3,
        txMenuCursor,
        ""
    );
}

static void drawTxCategoryMenu() {
    static const char* items[] = {"ТВ", "Проекторы", "Назад"};
    drawTxSimpleMenu("ГОТОВЫЕ ВАРИАНТЫ", items, 3, txCategoryCursor, "");
}

// =====================================================
// IR NOTICE
// =====================================================

static bool txBatchAnySent = false;
static uint32_t txNextBatchSendAt = 0;
static uint32_t txLastBatchDrawAt = 0;

static void txSelectCommand() {
    txCurrentCodes = nullptr;
    txCurrentCodeCount = 0;

    if (txProjectorMode) {
        if (txCommandCursor == 0) {
            txCurrentCodes = ProjPower_codes;
            txCurrentCodeCount = ProjPower_code_count;
        }
    } else {
        switch (txCommandCursor) {
            case 0: txCurrentCodes = TVPower_codes; txCurrentCodeCount = TVPower_code_count; break;
            case 1: txCurrentCodes = TVVolPlus_codes; txCurrentCodeCount = TVVolPlus_code_count; break;
            case 2: txCurrentCodes = TVVolMinus_codes; txCurrentCodeCount = TVVolMinus_code_count; break;
            case 3: txCurrentCodes = TVChPlus_codes; txCurrentCodeCount = TVChPlus_code_count; break;
            case 4: txCurrentCodes = TVChMinus_codes; txCurrentCodeCount = TVChMinus_code_count; break;
        }
    }

    // Вместо выбора одной модели отправляем весь массив по порядку.
    txModelCursor = 0;
    txBatchAnySent = false;
    txNextBatchSendAt = millis();
    txLastBatchDrawAt = 0;
    txState = 5;
}

static void drawTxCommands() {
    if (txProjectorMode) {
        static const char* projector[] = {"Power", "Назад"};
        drawTxSimpleMenu("ПРОЕКТОР", projector, 2,
            txCommandCursor, "UP/DOWN OK");
        return;
    }

    // Отдельная компактная раскладка для ТВ:
    // шесть строк помещаются на экран 128x64 и не пересекаются с подсказкой.
    static const char* tv[] = {
        "Power",
        "Громкость +",
        "Громкость -",
        "Канал +",
        "Канал -",
        "Назад"
    };

    u8g2.clearBuffer();

    drawMyString(u8g2, 3, 9, "КОМАНДЫ ТВ");
    u8g2.drawHLine(2, 12, 124);

    for (uint8_t i = 0; i < 6; ++i) {
        const int y = 20 + i * 8;

        if (i == txCommandCursor) {
            u8g2.drawBox(1, y - 7, 126, 8);
        } else if (i < 5) {
            u8g2.drawHLine(4, y + 1, 120);
        }

        drawMyString(
            u8g2,
            5,
            y,
            tv[i],
            i == txCommandCursor ? 0 : 1
        );
    }

    u8g2.sendBuffer();
}

// IR notice helpers объявлены заранее, так как используются в меню моделей.
static void setTxNotice(const char* message);
static void drawTxNoticeIfNeeded();

static void drawTxBatchProgress() {
    u8g2.clearBuffer();
    drawMyString(u8g2, 2, 11, "ОТПРАВКА ПО ОЧЕРЕДИ");

    if (!txCurrentCodes || txCurrentCodeCount == 0) {
        drawMyString(u8g2, 2, 31, "Нет встроенных кодов");
    } else {
        String progress = String(txModelCursor) + "/" + String(txCurrentCodeCount);
        drawMyString(u8g2, 2, 29, progress.c_str());

        size_t shownIndex = txModelCursor < txCurrentCodeCount
            ? txModelCursor : txCurrentCodeCount - 1;
        const char* model = txCurrentCodes[shownIndex].model;
        if (model) {
            String line = fitFileName(String(model), 122);
            drawMyString(u8g2, 2, 42, line.c_str());
        }
    }

    drawMyString(u8g2, 2, 62, "LEFT - отмена");
    u8g2.sendBuffer();
}

static void txSendEmbeddedBatchStep(Btn b) {
    if (b == B_LEFT) {
        txState = 4;
        setTxNotice("Отправка отменена");
        return;
    }

    if (!txCurrentCodes || txCurrentCodeCount == 0) {
        txState = 4;
        setTxNotice("Нет встроенных кодов");
        return;
    }

    if (txModelCursor >= txCurrentCodeCount) {
        txState = 4;
        if (txBatchAnySent) {
            tilkayoOnIRSuccess();
            setTxNotice("Все коды отправлены");
        } else {
            setTxNotice("Не удалось отправить коды");
        }
        return;
    }

    // Не блокируем цикл дополнительной задержкой. Между передачами
    // оставляем короткий интервал, чтобы соседние ИК-кадры не слипались.
    if ((int32_t)(millis() - txNextBatchSendAt) < 0) {
        return;
    }

    if (irSendEmbeddedCode(txCurrentCodes[txModelCursor])) {
        txBatchAnySent = true;
    }

    ++txModelCursor;
    txNextBatchSendAt = millis() + 40;

    if (txModelCursor >= txCurrentCodeCount) {
        txState = 4;
        if (txBatchAnySent) {
            tilkayoOnIRSuccess();
            setTxNotice("Все коды отправлены");
        } else {
            setTxNotice("Не удалось отправить коды");
        }
    }
}

static void setTxNotice(const char* message) {
    txNotice = message;
    txNoticeUntil = millis() + 1800;
}

static void drawTxNoticeIfNeeded() {
    if (txNotice.length() &&
        (int32_t)(txNoticeUntil - millis()) > 0) {

        u8g2.drawBox(0, 51, 128, 13);
        drawMyString(u8g2, 2, 61, txNotice.c_str(), 0);
    }
    else {
        txNotice = "";
    }
}

// =====================================================
// IR BROWSE
// =====================================================

static void txOpenManualBrowse() {
    txManualBrowse = true;
    txBrowseRoot = "/";
    currentPath = "/";

    refreshFileList(2);

    txState = 2;
}

static void txGoBack() {
    if (txState == 5) { txState = 4; return; }
    if (txState == 4) { txState = 1; return; }
    if (txState == 3) {
        txState = 2;
        txActionCursor = 0;
        txActionScroll = 0;
        return;
    }

    if (txState == 2) {
        if (!txManualBrowse && currentPath == txBrowseRoot) {
            txState = 1;
            return;
        }

        if (currentPath != "/") {
            currentPath.remove(currentPath.length() - 1);

            int slash = currentPath.lastIndexOf('/');

            if (slash <= 0) {
                currentPath = "/";
            }
            else {
                currentPath = currentPath.substring(0, slash + 1);
            }

            refreshFileList(2);
            return;
        }

        txState = 0;
        return;
    }

    if (txState == 1) {
        txState = 0;
        return;
    }

    if (txState == 0) {
        menuForceExit();
    }
}

// =====================================================
// IR ACTIONS
// =====================================================

static void txSendAction(uint16_t index) {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 28, "Отправка ИК...");
    u8g2.sendBuffer();

    bool ok = irSendActionFromFile(
        txSelectedFile.c_str(),
        index
    );

    if (ok) {
        tilkayoOnIRSuccess();
        setTxNotice("Команда отправлена");
    }
    else {
        setTxNotice("Ошибка отправки");
    }
}

static void txOpenSelectedFile() {
    if (fileCount == 0 || fileCursor >= fileCount) {
        return;
    }

    if (isDir[fileCursor]) {
        if (fileNames[fileCursor] == ".." &&
            !txManualBrowse &&
            currentPath == txBrowseRoot) {

            txState = 1;
            return;
        }

        enterSelectedFolder();
        return;
    }

    txSelectedFile = makePath(fileNames[fileCursor]);

    txActionCount = irGetActionCount(txSelectedFile.c_str());

    if (txActionCount == 0) {
        setTxNotice("Нет команд в файле");
        return;
    }

    txActionCursor = 0;
    txActionScroll = 0;

    if (txActionCount == 1) {
        txSendAction(0);
        return;
    }

    txState = 3;
}

static void drawTxActions() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 10, "ВЫБОР ДЕЙСТВИЯ");

    if (txActionCount == 0) {
        drawMyString(u8g2, 2, 35, "Нет действий");
        drawMyString(u8g2, 2, 62, "LEFT-назад");
        u8g2.sendBuffer();
        return;
    }

    u8g2.drawFrame(0, 14, 128, 38);

    for (uint8_t i = 0; i < VISIBLE_ROWS; i++) {
        uint16_t idx = txActionScroll + i;

        if (idx >= txActionCount) {
            break;
        }

        char actionName[64] = "Команда";

        irGetActionName(
            txSelectedFile.c_str(),
            idx,
            actionName,
            sizeof(actionName)
        );

        int y = 23 + i * 7;

        if (idx == txActionCursor) {
            u8g2.drawBox(1, y - 6, 126, 7);
        }

        String line = fitFileName(String(actionName), 122);

        drawMyString(
            u8g2,
            2,
            y,
            line.c_str(),
            idx == txActionCursor ? 0 : 1
        );
    }

    drawMyString(u8g2, 2, 62, "OK-отправить LEFT-назад");

    drawTxNoticeIfNeeded();

    u8g2.sendBuffer();
}

static void handleTxActionNav(Btn b) {
    if (b == B_UP && txActionCursor > 0) {
        txActionCursor--;

        if (txActionCursor < txActionScroll) {
            txActionScroll = txActionCursor;
        }
    }
    else if (b == B_DOWN &&
             txActionCursor + 1 < txActionCount) {

        txActionCursor++;

        if (txActionCursor >= txActionScroll + VISIBLE_ROWS) {
            txActionScroll =
                txActionCursor - VISIBLE_ROWS + 1;
        }
    }
    else if (b == B_LEFT) {
        txGoBack();
    }
    else if (b == B_OK && txActionCount > 0) {
        txSendAction(txActionCursor);
    }
}

// =====================================================
// TXT VIEWER
// =====================================================

static bool loadTxt(const String& path) {
    textLineCount = 0;
    textViewTop = 0;

    FS* fs = getFS();

    File f = fs->open(path, FILE_READ);

    if (!f || f.isDirectory()) {
        if (f) {
            f.close();
        }

        return false;
    }

    String line;

    while (f.available() && textLineCount < MAX_LINES) {
        char c = (char)f.read();

        if (c == '\r') {
            continue;
        }

        if (c == '\n') {
            textLines[textLineCount++] = line;
            line = "";
        }
        else if (line.length() < 120) {
            line += c;
        }
    }

    if (line.length() && textLineCount < MAX_LINES) {
        textLines[textLineCount++] = line;
    }

    f.close();

    return true;
}

static void drawTxtViewer() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 10, currentFile.c_str());

    for (uint8_t i = 0; i < 5; i++) {
        uint8_t idx = textViewTop + i;

        if (idx >= textLineCount) {
            break;
        }

        String line = textLines[idx];

        while (line.length() > 40) {
            int pos = line.length() - 1;

            while (pos > 0 &&
                   ((line[pos] & 0xC0) == 0x80)) {
                pos--;
            }

            line.remove(pos);
        }

        drawMyString(
            u8g2,
            2,
            22 + i * 8,
            line.c_str()
        );
    }

    u8g2.sendBuffer();
}

// =====================================================
// CALCULATOR
// =====================================================

static char calcBuf[32] = "0";
static bool calcNewEntry = true;

static uint8_t calcCursorX = 4;
static uint8_t calcCursorY = 2;

const char* calcLabels[3][6] = {
    {"7", "8", "9", "*", "-", "C"},
    {"4", "5", "6", "/", "+", "="},
    {"1", "2", "3", ".", "0", "00"}
};

static void calcDraw() {
    u8g2.clearBuffer();

    u8g2.setDrawColor(1);

    drawMyString(u8g2, 0, 12, "Calc:");
    drawMyString(u8g2, 45, 12, calcBuf);

    u8g2.drawLine(0, 15, 128, 15);

    for (int y = 0; y < 3; y++) {
        for (int x = 0; x < 6; x++) {
            int posX = x * 21 + 1;
            int posY = 18 + y * 13;

            bool selected =
                (x == calcCursorX && y == calcCursorY);

            u8g2.setDrawColor(1);

            if (selected) {
                u8g2.drawBox(posX, posY, 20, 12);
            }
            else {
                u8g2.drawFrame(posX, posY, 20, 12);
            }

            const char* label = calcLabels[y][x];

            int textWidth = strlen(label) * 6;
            int textX = posX + (20 - textWidth) / 2;

            drawMyString(
                u8g2,
                textX,
                posY + 9,
                label,
                selected ? 0 : 1,
                false
            );

            u8g2.setDrawColor(1);
        }
    }

    u8g2.sendBuffer();
}

// =====================================================
// WEB UI
// =====================================================

static void drawWebUI() {
    u8g2.clearBuffer();

    drawMyString(u8g2, 2, 10, "WIFI: ESP-NALE");
    drawMyString(u8g2, 2, 24, "WIFI PASS: espnale15");
    drawMyString(u8g2, 2, 38, "HTML USER: nale");
    drawMyString(u8g2, 2, 51, "HTML PASS: admin");
    drawMyString(u8g2, 2, 62, "http://espnale.local");

    u8g2.sendBuffer();
}

// =====================================================
// APP START
// =====================================================

void appStart(App a) {
    if (a == APP_GAMES) {
        gamesStart();
    }

    if (a == APP_SD ||
        a == APP_TX ||
        a == APP_AUDIO) {

        closeFileSystem();

        delay(50);

        currentPath = "/";
        storageApp = a;
        storageError = false;
        storageCursor = 0;

        okPressPending = false;
        okLongPressTriggered = false;
        deleteConfirmActive = false;
        deleteWaitRelease = false;
        deleteTargetPath = "";
        deleteTargetName = "";
        deleteNotice = "";

        storageSelectActive = true;
    }

    if (a == APP_INFO) {
        infoState = 0;
        infoCursor = 0;
        tilkayoScroll = 0;

        infoDraw();
    }

    if (a == APP_WEBUI) {
        drawWebUI();
    }

    if (a == APP_CALC) {
        strcpy(calcBuf, "0");

        calcNewEntry = true;
        calcCursorX = 4;
        calcCursorY = 2;
    }

    if (a == APP_TILKAYO) {
        tilkayoStart();
    }
}

// =====================================================
// APP LOOP
// =====================================================

void appLoop(App a) {
    if (a == APP_GAMES) {
        gamesLoop();
        return;
    }

    if (a == APP_TILKAYO) {
        tilkayoLoop();
        return;
    }

    // -------------------------------------------------
    // STORAGE PICKER
    // -------------------------------------------------

    if ((a == APP_SD ||
         a == APP_TX ||
         a == APP_AUDIO) &&
        storageSelectActive) {

        Btn storageButton = buttonsRead();

        if (storageButton == B_UP ||
            storageButton == B_DOWN) {

            storageCursor = storageCursor == 0 ? 1 : 0;
            storageError = false;
        }

        if (storageButton == B_OK) {
            bool useLittleFS = (storageCursor == 1);

            if (mountFileSystem(useLittleFS)) {
                storageSelectActive = false;
                storageError = false;

                prepareFileListForApp(storageApp);
            }
            else {
                storageError = true;
            }
        }

        drawStoragePicker();
        return;
    }

    // -------------------------------------------------
    // INFO
    // -------------------------------------------------

    if (a == APP_INFO) {
        Btn b = buttonsRead();

        if (infoState == 0) {
            if (b == B_UP && infoCursor > 0) {
                infoCursor--;
            }
            else if (b == B_DOWN && infoCursor < 1) {
                infoCursor++;
            }
            else if (b == B_OK) {
                infoState = infoCursor + 1;

                if (infoState == 2) {
                    tilkayoScroll = 0;
                }
            }
        }
        else if (infoState == 1) {
            if (b == B_OK || b == B_LEFT) {
                infoState = 0;
            }
        }
        else if (infoState == 2) {
            const uint8_t maxScroll =
                (TILKAYO_LINE_COUNT > TILKAYO_VISIBLE_LINES)
                ? TILKAYO_LINE_COUNT - TILKAYO_VISIBLE_LINES
                : 0;

            if (b == B_DOWN && tilkayoScroll < maxScroll) {
                tilkayoScroll++;
            }
            else if (b == B_UP && tilkayoScroll > 0) {
                tilkayoScroll--;
            }
            else if (b == B_OK || b == B_LEFT) {
                infoState = 0;
                tilkayoScroll = 0;
            }
        }

        infoDraw();
        return;
    }

    // -------------------------------------------------
    // FILE MANAGER
    // -------------------------------------------------

    if (a == APP_SD) {
        Btn b = buttonsRead();

        if (sdState == 0) {
            if (deleteConfirmActive) {
                handleDeleteConfirm(b);
                drawDeleteConfirm();
                return;
            }

            handleListNav(b);

            bool shortOk = updateOkHold(b);

            if (shortOk && fileCount > 0 &&
                fileCursor < fileCount) {

                if (isDir[fileCursor]) {
                    enterSelectedFolder();
                }
                else {
                    String name = fileNames[fileCursor];

                    String lower = name;
                    lower.toLowerCase();

                    if (lower.endsWith(".txt")) {
                        currentFile = name;

                        if (loadTxt(makePath(name))) {
                            sdState = 1;
                        }
                    }
                }
            }

            const char* title =
                usingLittleFS ? "LFS: ФАЙЛЫ" : "SD: ФАЙЛЫ";

            drawFileList(title, "OK-откр hold-удал");
            drawDeleteNoticeIfNeeded();
            u8g2.sendBuffer();
        }
        else {
            if (b == B_DOWN &&
                textViewTop + 5 < textLineCount) {
                textViewTop++;
            }

            if (b == B_UP && textViewTop > 0) {
                textViewTop--;
            }

            if (b == B_OK || b == B_LEFT) {
                sdState = 0;
            }

            drawTxtViewer();
        }

        return;
    }

    // -------------------------------------------------
    // IR TRANSMITTER
    // -------------------------------------------------

    if (a == APP_TX) {
        Btn b = buttonsRead();

        // Главное меню ИК
        if (txState == 0) {
            if (b == B_UP && txMenuCursor > 0) {
                txMenuCursor--;
            }
            else if (b == B_DOWN && txMenuCursor < 2) {
                txMenuCursor++;
            }
            else if (b == B_LEFT) {
                menuForceExit();
                return;
            }
            else if (b == B_OK) {
                if (txMenuCursor == 0) {
                    txState = 1;
                    txCategoryCursor = 0;
                }
                else if (txMenuCursor == 1) {
                    txOpenManualBrowse();
                }
                else {
                    menuForceExit();
                    return;
                }
            }

            drawTxMainMenu();
            return;
        }

        // Категории готовых вариантов
        if (txState == 1) {
            if (b == B_UP && txCategoryCursor > 0) {
                txCategoryCursor--;
            }
            else if (b == B_DOWN && txCategoryCursor < 2) {
                txCategoryCursor++;
            }
            else if (b == B_LEFT) {
                txState = 0;
            }
            else if (b == B_OK) {
                if (txCategoryCursor < 2) {
                    txProjectorMode = (txCategoryCursor == 1);
                    txCommandCursor = 0;
                    txState = 4;
                } else {
                    txState = 0;
                }
            }

            drawTxCategoryMenu();
            return;
        }

        if (txState == 4) {
            uint8_t last = txProjectorMode ? 1 : 5;
            if (b == B_UP && txCommandCursor > 0) --txCommandCursor;
            else if (b == B_DOWN && txCommandCursor < last) ++txCommandCursor;
            else if (b == B_LEFT) txGoBack();
            else if (b == B_OK) { if (txCommandCursor == last) txGoBack(); else txSelectCommand(); }
            if (txState == 4) drawTxCommands(); else drawTxCategoryMenu();
            return;
        }
        if (txState == 5) {
            txSendEmbeddedBatchStep(b);

            // Не перерисовываем OLED на каждом проходе appLoop:
            // это заметно тормозило перебор большого массива кодов.
            if (txState == 5) {
                if (txLastBatchDrawAt == 0 ||
                    (uint32_t)(millis() - txLastBatchDrawAt) >= 250) {
                    drawTxBatchProgress();
                    txLastBatchDrawAt = millis();
                }
            } else {
                drawTxCommands();
            }
            return;
        }

        // Список действий выбранного .ir-файла
        if (txState == 3) {
            handleTxActionNav(b);
            drawTxActions();
            return;
        }

        // Просмотр .ir-файлов
        if (txState == 2) {
            if (deleteConfirmActive) {
                handleDeleteConfirm(b);
                drawDeleteConfirm();
                return;
            }

            if (b == B_LEFT) {
                txGoBack();

                if (txState == 0) {
                    drawTxMainMenu();
                }
                else if (txState == 1) {
                    drawTxCategoryMenu();
                }
                else {
                    drawFileList(
                        usingLittleFS ? "ИК: LFS" : "ИК: SD",
                        "OK-выбор LEFT-назад"
                    );
                }

                return;
            }

            handleListNav(b);

            bool shortOk = updateOkHold(b);

            if (shortOk) {
                txOpenSelectedFile();
            }

            if (txState == 2) {
                drawFileList(
                    usingLittleFS ? "ИК: LFS" : "ИК: SD",
                    "OK-выбор LEFT-назад"
                );

                drawDeleteNoticeIfNeeded();
                drawTxNoticeIfNeeded();

                u8g2.sendBuffer();
            }
            else if (txState == 3) {
                drawTxActions();
            }

            return;
        }

        return;
    }

    // -------------------------------------------------
    // AUDIO
    // -------------------------------------------------

    if (a == APP_AUDIO) {
        Btn b = buttonsRead();

        if (deleteConfirmActive) {
            handleDeleteConfirm(b);
            drawDeleteConfirm();
            return;
        }

        handleListNav(b);

        bool shortOk = updateOkHold(b);

        if (shortOk && fileCount > 0 &&
            fileCursor < fileCount) {

            if (isDir[fileCursor]) {
                enterSelectedFolder();
            }
            else {
                String name = fileNames[fileCursor];

                u8g2.clearBuffer();

                drawMyString(u8g2, 2, 20, "Играет:");
                drawMyString(u8g2, 2, 35, name.c_str());
                drawMyString(u8g2, 2, 63, "OK-стоп");

                u8g2.sendBuffer();

                delay(2000);
            }
        }

        drawFileList("АУДИО (MP3)", "OK-выбор hold-удал");
        drawDeleteNoticeIfNeeded();
        u8g2.sendBuffer();

        return;
    }

    // -------------------------------------------------
    // WEB UI
    // -------------------------------------------------

    if (a == APP_WEBUI) {
        drawWebUI();
        return;
    }

    // -------------------------------------------------
    // CALCULATOR
    // -------------------------------------------------

    if (a == APP_CALC) {
        Btn b = buttonsRead();

        if (b == B_UP) {
            if (calcCursorY > 0) {
                calcCursorY--;
            }
        }

        if (b == B_DOWN) {
            if (calcCursorY < 2) {
                calcCursorY++;
            }
        }

        if (b == B_LEFT) {
            if (calcCursorX > 0) {
                calcCursorX--;
            }
        }

        if (b == B_RIGHT) {
            if (calcCursorX < 5) {
                calcCursorX++;
            }
        }

        if (b == B_OK) {
            char key =
                calcLabels[calcCursorY][calcCursorX][0];

            if (key == 'C') {
                strcpy(calcBuf, "0");
                calcNewEntry = true;
            }
            else if (key == '=') {
                float num1 = 0;
                float num2 = 0;

                char op = 0;

                int i = 0;
                int len = strlen(calcBuf);

                while (i < len &&
                       ((calcBuf[i] >= '0' &&
                         calcBuf[i] <= '9') ||
                        calcBuf[i] == '.')) {
                    i++;
                }

                if (i > 0) {
                    char temp[16];

                    strncpy(temp, calcBuf, i);
                    temp[i] = '\0';

                    num1 = atof(temp);
                }

                if (i < len) {
                    op = calcBuf[i];
                    i++;
                }

                int start2 = i;

                while (i < len &&
                       ((calcBuf[i] >= '0' &&
                         calcBuf[i] <= '9') ||
                        calcBuf[i] == '.')) {
                    i++;
                }

                if (i > start2) {
                    char temp[16];

                    strncpy(
                        temp,
                        &calcBuf[start2],
                        i - start2
                    );

                    temp[i - start2] = '\0';

                    num2 = atof(temp);
                }

                float res = 0;

                bool calcSuccess = true;

                if (op == '+') {
                    res = num1 + num2;
                }
                else if (op == '-') {
                    res = num1 - num2;
                }
                else if (op == '*') {
                    res = num1 * num2;
                }
                else if (op == '/') {
                    if (num2 != 0) {
                        res = num1 / num2;
                    }
                    else {
                        res = 0;
                        calcSuccess = false;
                    }
                }
                else {
                    res = num1;
                }

                char resStr[32];

                sprintf(resStr, "%.4f", res);

                int rlen = strlen(resStr);

                while (rlen > 0 &&
                       resStr[rlen - 1] == '0') {
                    resStr[rlen - 1] = '\0';
                    rlen--;
                }

                if (rlen > 0 &&
                    resStr[rlen - 1] == '.') {
                    resStr[rlen - 1] = '\0';
                }

                strcpy(calcBuf, resStr);
                calcNewEntry = true;

                if (calcSuccess) {
                    tilkayoOnCalcSuccess();
                }
            }
            else {
                if (calcNewEntry) {
                    calcBuf[0] = key;
                    calcBuf[1] = '\0';

                    calcNewEntry = false;
                }
                else if (strlen(calcBuf) < 15) {
                    int len = strlen(calcBuf);

                    calcBuf[len] = key;
                    calcBuf[len + 1] = '\0';
                }
            }
        }

        calcDraw();
        return;
    }
}

// =====================================================
// APP STOP
// =====================================================

void appStop(App a) {
    if (a == APP_GAMES) {
        gamesStop();
    }

    if (a == APP_SD ||
        a == APP_TX ||
        a == APP_AUDIO) {

        storageSelectActive = false;
        storageError = false;

        okPressPending = false;
        okLongPressTriggered = false;
        deleteConfirmActive = false;
        deleteWaitRelease = false;

        closeFileSystem();
    }

    if (a == APP_INFO) {
        infoState = 0;
        infoCursor = 0;
        tilkayoScroll = 0;
    }

    if (a == APP_TILKAYO) {
        tilkayoStop();
    }
}
