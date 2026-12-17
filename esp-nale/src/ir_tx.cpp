
#include "ir_tx.h"
#include "config.h"
#include "ir_codes_embedded.h"

#include <Arduino.h>
#include <IRremote.hpp>
#include <SD.h>
#include <LittleFS.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// Отладка IR по умолчанию выключена.
// #define IR_DEBUG 1

#ifdef IR_DEBUG
    #define IR_LOG(...) Serial.printf(__VA_ARGS__)
#else
    #define IR_LOG(...) ((void)0)
#endif

// =====================================================
// СОСТОЯНИЕ
// =====================================================

static bool irInitialized = false;
static bool irUseLittleFS = false;

static constexpr uint16_t MAX_RAW_TIMINGS = 1024;
static uint16_t rawTimings[MAX_RAW_TIMINGS];

// =====================================================
// СТРУКТУРА СИГНАЛА
// =====================================================

struct IRSignal {
    String name;
    String type;
    String protocol;
    String address;
    String command;
    String frequency;
    String dutyCycle;
    String data;
};

// =====================================================
// КЭШ ДЕЙСТВИЙ
// =====================================================

struct ActionMeta {
    String name;
    uint32_t offset;
};

static String cachePath;
static std::vector<ActionMeta> cacheActions;
static bool cacheValid = false;

static void invalidateCache() {
    cachePath = "";
    cacheActions.clear();
    cacheValid = false;
}

// =====================================================
// ВЫБОР ФАЙЛОВОЙ СИСТЕМЫ
// =====================================================

void irSetStorage(bool useLittleFS) {
    irUseLittleFS = useLittleFS;
    invalidateCache();

    IR_LOG("[IR] Storage: %s\n",
           irUseLittleFS ? "LittleFS" : "SD");
}

void irInvalidateCache() {
    invalidateCache();
}

// =====================================================
// INIT
// =====================================================

void irInit() {
    if (irInitialized) return;

    pinMode(IR_TX_PIN, OUTPUT);
    digitalWrite(IR_TX_PIN, LOW);

    IrSender.begin(IR_TX_PIN, DISABLE_LED_FEEDBACK);

    irInitialized = true;

    IR_LOG("[IR] TX init\n");
}

// =====================================================
// NEC
// =====================================================

void irSendNEC(uint32_t code) {
    if (!irInitialized) {
        irInit();
    }

    IrSender.sendNECMSB(code, 32);

    IR_LOG("[IR] NEC: 0x%08lX\n",
           (unsigned long)code);
}

// =====================================================
// ОТКРЫТИЕ IR-ФАЙЛА
// =====================================================

static File openIRFile(const char* path) {
    File file;

    if (!path || !path[0]) {
        return file;
    }

    if (irUseLittleFS) {
        file = LittleFS.open(path, FILE_READ);

        if (!file) {
            IR_LOG("[IR] Open LittleFS fail: %s\n", path);
        }

        return file;
    }

    if (SD.cardType() == CARD_NONE) {
        return file;
    }

    file = SD.open(path, FILE_READ);

    if (!file) {
        IR_LOG("[IR] Open SD fail: %s\n", path);
    }

    return file;
}

// =====================================================
// КЭШ ДЕЙСТВИЙ
// =====================================================

static bool ensureCache(const char* path) {
    if (!path || !path[0]) {
        return false;
    }

    if (cacheValid && cachePath == String(path)) {
        return true;
    }

    invalidateCache();
    cachePath = String(path);

    File file = openIRFile(path);

    if (!file || file.isDirectory()) {
        if (file) {
            file.close();
        }

        return false;
    }

    while (file.available()) {
        uint32_t pos = file.position();

        String line = file.readStringUntil('\n');
        line.trim();

        if (line.startsWith("name:")) {
            ActionMeta meta;

            meta.name = line.substring(5);
            meta.name.trim();
            meta.offset = pos;

            cacheActions.push_back(meta);
        }
    }

    file.close();

    cacheValid = true;

    return true;
}

// =====================================================
// HEX-ПАРСИНГ FLIPPER
// =====================================================

static bool isHexChar(char c) {
    return
        (c >= '0' && c <= '9') ||
        (c >= 'A' && c <= 'F') ||
        (c >= 'a' && c <= 'f');
}

static bool parseFlipperValue(
    const String& input,
    uint32_t& result
) {
    result = 0;

    const char* p = input.c_str();

    uint8_t bytes[4] = {0, 0, 0, 0};
    uint8_t count = 0;

    while (*p) {
        while (*p && isspace((unsigned char)*p)) {
            p++;
        }

        if (!*p) {
            break;
        }

        if (count >= 4) {
            return false;
        }

        // Каждый байт обязан содержать ровно две HEX-цифры.
        // Проверяем p[1] до чтения второго символа токена.
        if (!p[0] || !p[1] ||
            !isHexChar(p[0]) ||
            !isHexChar(p[1])) {
            return false;
        }

        char token[3] = {
            p[0],
            p[1],
            '\0'
        };

        p += 2;

        if (*p && !isspace((unsigned char)*p)) {
            return false;
        }

        char* endPtr = nullptr;

        unsigned long parsed = strtoul(
            token,
            &endPtr,
            16
        );

        if (endPtr == token ||
            *endPtr != '\0' ||
            parsed > 255) {
            return false;
        }

        bytes[count++] = (uint8_t)parsed;
    }

    if (count != 4) {
        return false;
    }

    result =
        ((uint32_t)bytes[0]) |
        ((uint32_t)bytes[1] << 8) |
        ((uint32_t)bytes[2] << 16) |
        ((uint32_t)bytes[3] << 24);

    return true;
}

// =====================================================
// ЧИСЛОВОЙ ПАРСИНГ
// =====================================================

static uint32_t getNumber(const String& value) {
    String temp = value;
    temp.trim();

    if (temp.length() == 0) {
        return 0;
    }

    const char* start = temp.c_str();

    char* endPtr = nullptr;

    unsigned long result = strtoul(
        start,
        &endPtr,
        10
    );

    if (endPtr == start || *endPtr != '\0') {
        return 0;
    }

    return (uint32_t)result;
}

// =====================================================
// RAW-ПАРСИНГ
// =====================================================

static bool parseRawData(
    const String& data,
    uint16_t& count
) {
    count = 0;

    const char* p = data.c_str();

    while (*p) {
        while (*p && isspace((unsigned char)*p)) {
            p++;
        }

        if (!*p) {
            break;
        }

        if (count >= MAX_RAW_TIMINGS) {
            return false;
        }

        char* endPtr = nullptr;

        unsigned long value = strtoul(
            p,
            &endPtr,
            10
        );

        if (endPtr == p ||
            value == 0 ||
            value > 65535) {
            return false;
        }

        if (*endPtr != '\0' &&
            !isspace((unsigned char)*endPtr)) {
            return false;
        }

        rawTimings[count++] = (uint16_t)value;

        p = endPtr;
    }

    return count > 0;
}

// =====================================================
// ОТПРАВКА RAW
// =====================================================

static bool sendRawSignal(const IRSignal& signal) {
    uint16_t count = 0;

    if (!parseRawData(signal.data, count)) {
        IR_LOG("[IR] Invalid RAW data\n");
        return false;
    }

    uint32_t frequency = getNumber(signal.frequency);

    if (frequency < 10000 ||
        frequency > 100000) {
        frequency = 38000;
    }

    IrSender.sendRaw(
        rawTimings,
        count,
        (uint8_t)(frequency / 1000)
    );

    IR_LOG(
        "[IR] RAW sent, timings=%u, freq=%lu\n",
        count,
        (unsigned long)frequency
    );

    return true;
}

// =====================================================
// ОТПРАВКА PARSED
// =====================================================

static bool sendParsedSignal(const IRSignal& signal) {
    uint32_t address = 0;
    uint32_t command = 0;

    if (!parseFlipperValue(
            signal.address,
            address
        )) {
        IR_LOG("[IR] Invalid address\n");
        return false;
    }

    if (!parseFlipperValue(
            signal.command,
            command
        )) {
        IR_LOG("[IR] Invalid command\n");
        return false;
    }

    String protocol = signal.protocol;
    protocol.trim();

    if (protocol == "NEC" ||
        protocol == "NECext") {

        IrSender.write(
            NEC,
            (uint16_t)address,
            (uint16_t)command,
            0
        );

        return true;
    }

    if (protocol == "Samsung32") {
        IrSender.write(
            SAMSUNG,
            (uint16_t)address,
            (uint16_t)command,
            0
        );

        return true;
    }

    if (protocol == "RC5" ||
        protocol == "RC5X") {

        IrSender.write(
            RC5,
            (uint16_t)address,
            (uint16_t)command,
            0
        );

        return true;
    }

    if (protocol == "RC6") {
        IrSender.write(
            RC6,
            (uint16_t)address,
            (uint16_t)command,
            0
        );

        return true;
    }

    if (protocol == "SIRC" ||
        protocol == "SIRC15" ||
        protocol == "SIRC20") {

        uint8_t bits = 12;

        if (protocol == "SIRC15") {
            bits = 15;
        } else if (protocol == "SIRC20") {
            bits = 20;
        }

        IrSender.sendSony(
            (uint16_t)address,
            (uint16_t)command,
            0,
            bits
        );

        return true;
    }

    if (protocol == "Kaseikyo") {
        IrSender.write(
            KASEIKYO,
            (uint16_t)address,
            (uint16_t)command,
            0
        );

        return true;
    }

    IR_LOG("[IR] Unsupported protocol: %s\n",
           protocol.c_str());

    return false;
}

// =====================================================
// ОБЩАЯ ОТПРАВКА
// =====================================================

static bool sendSignal(const IRSignal& signal) {
    if (!irInitialized) {
        irInit();
    }

    // Не зависим от регистра и случайных пробелов в type.
    String type = signal.type;
    type.trim();
    type.toLowerCase();

    if (type.length() == 0 || type == "parsed") {
        return sendParsedSignal(signal);
    }

    if (type == "raw") {
        return sendRawSignal(signal);
    }

    IR_LOG("[IR] Unsupported type: %s\\n",
           type.c_str());

    return false;
}

// =====================================================
// ОТПРАВКА ВСТРОЕННОГО КОДА
// =====================================================

bool irSendEmbeddedCode(const EmbeddedIRCode& code) {
    if (!irInitialized) {
        irInit();
    }

    IRSignal signal;

    signal.name = code.model ? code.model : "";
    signal.type = code.type ? code.type : "parsed";
    signal.protocol = code.protocol ? code.protocol : "";
    signal.address = code.address ? code.address : "";
    signal.command = code.command ? code.command : "";
    signal.frequency = code.frequency ? code.frequency : "38000";
    signal.dutyCycle = "";
    signal.data = code.data ? code.data : "";

    IR_LOG("[IR] Embedded model: %s\n",
           code.model ? code.model : "unknown");

    IR_LOG("[IR] Embedded type: %s\n",
           signal.type.c_str());

    return sendSignal(signal);
}

// =====================================================
// ЧТЕНИЕ ДЕЙСТВИЯ ПО СМЕЩЕНИЮ
// =====================================================

static bool readActionAt(
    File& file,
    uint32_t offset,
    IRSignal& result
) {
    result = IRSignal();

    if (!file.seek(offset)) {
        return false;
    }

    bool started = false;

    while (file.available()) {
        String line = file.readStringUntil('\n');
        line.trim();

        if (line.length() == 0 ||
            line.startsWith("#")) {
            continue;
        }

        if (line.startsWith("name:")) {
            if (started) {
                break;
            }

            result.name = line.substring(5);
            result.name.trim();

            started = true;
            continue;
        }

        if (!started) {
            continue;
        }

        int colon = line.indexOf(':');

        if (colon < 0) {
            continue;
        }

        String key = line.substring(0, colon);
        String value = line.substring(colon + 1);

        key.trim();
        value.trim();

        if (key == "type") {
            result.type = value;
        } else if (key == "protocol") {
            result.protocol = value;
        } else if (key == "address") {
            result.address = value;
        } else if (key == "command") {
            result.command = value;
        } else if (key == "frequency") {
            result.frequency = value;
        } else if (key == "duty_cycle") {
            result.dutyCycle = value;
        } else if (key == "data") {
            result.data = value;
        }
    }

    return started;
}

// =====================================================
// ПУБЛИЧНЫЙ API
// =====================================================

uint16_t irGetActionCount(const char* path) {
    if (!ensureCache(path)) {
        return 0;
    }

    return (uint16_t)cacheActions.size();
}

bool irGetActionName(
    const char* path,
    uint16_t index,
    char* output,
    size_t outputSize
) {
    if (!output || outputSize == 0) {
        return false;
    }

    output[0] = '\0';

    if (!ensureCache(path)) {
        return false;
    }

    if (index >= cacheActions.size()) {
        return false;
    }

    const String& name = cacheActions[index].name;

    if (name.length() == 0) {
        return false;
    }

    strncpy(
        output,
        name.c_str(),
        outputSize - 1
    );

    output[outputSize - 1] = '\0';

    return true;
}

// =====================================================
// ОТПРАВКА ДЕЙСТВИЯ ИЗ ФАЙЛА
// =====================================================

bool irSendActionFromFile(
    const char* path,
    uint16_t index
) {
    if (!ensureCache(path)) {
        return false;
    }

    if (index >= cacheActions.size()) {
        return false;
    }

    File file = openIRFile(path);

    if (!file || file.isDirectory()) {
        if (file) {
            file.close();
        }

        return false;
    }

    IRSignal signal;

    bool ok = readActionAt(
        file,
        cacheActions[index].offset,
        signal
    );

    file.close();

    if (!ok) {
        return false;
    }

    return sendSignal(signal);
}

// =====================================================
// ОТПРАВКА ВСЕХ ДЕЙСТВИЙ ИЗ ФАЙЛА
// =====================================================

bool irSendFromFile(const char* path) {
    if (!ensureCache(path)) {
        return false;
    }

    if (cacheActions.empty()) {
        return false;
    }

    File file = openIRFile(path);

    if (!file || file.isDirectory()) {
        if (file) {
            file.close();
        }

        return false;
    }

    bool sent = false;

    for (size_t i = 0; i < cacheActions.size(); i++) {
        IRSignal signal;

        if (readActionAt(
                file,
                cacheActions[i].offset,
                signal
            )) {

            if (sendSignal(signal)) {
                sent = true;
            }
        }

        delay(150);
    }

    file.close();

    return sent;
}
