
#pragma once

#include <Arduino.h>

struct EmbeddedIRCode {
    const char* model;
    const char* action;
    const char* type;
    const char* protocol;
    const char* address;
    const char* command;
    const char* frequency;
    const char* data;

    // Совместимость со старыми записями на 4 поля.
    EmbeddedIRCode(
        const char* model,
        const char* protocol,
        const char* address,
        const char* command
    )
        : model(model),
          action(""),
          type("parsed"),
          protocol(protocol),
          address(address),
          command(command),
          frequency("38000"),
          data("")
    {}

    // Новый формат на 8 полей.
    EmbeddedIRCode(
        const char* model,
        const char* action,
        const char* type,
        const char* protocol,
        const char* address,
        const char* command,
        const char* frequency,
        const char* data
    )
        : model(model),
          action(action),
          type(type),
          protocol(protocol),
          address(address),
          command(command),
          frequency(frequency),
          data(data)
    {}
};
