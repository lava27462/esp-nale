
#pragma once
#include "ir_codes_embedded.h"


#include <Arduino.h>
#include <stddef.h>

void irInit();

// false = SD, true = LittleFS
void irSetStorage(bool useLittleFS);

void irSendNEC(uint32_t code);

uint16_t irGetActionCount(const char* path);

bool irGetActionName(
    const char* path,
    uint16_t index,
    char* output,
    size_t outputSize
);

bool irSendActionFromFile(
    const char* path,
    uint16_t index
);

bool irSendFromFile(const char* path);
bool irSendEmbeddedCode(const char* model, const char* action);
bool irSendEmbeddedCode(const EmbeddedIRCode& code);