#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <ESPmDNS.h>

#include "config.h"
#include "buttons.h"
#include "menu.h"
#include "ir_tx.h"
#include "web_server.h"

#define AP_SSID      "ESP-NALE"
#define AP_PASSWORD  "espnale15"
#define AP_CHANNEL   1
#define MDNS_NAME    "espnale"      // -> http://espnale.local


static bool startWifiAP() {
    WiFi.persistent(false);
    WiFi.mode(WIFI_AP);
    delay(300);

    // Мощность ДО softAP (иначе на твоей плате сеть не светит)
    WiFi.setTxPower(WIFI_POWER_8_5dBm);

    bool ok = WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, 4);
    if (!ok) {
        Serial.println("softAP FAILED");
        return false;
    }

    WiFi.setSleep(false);
    delay(500);

    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());

    // mDNS только после того, как AP поднялся
    if (MDNS.begin(MDNS_NAME)) {
        MDNS.addService("http", "tcp", 80);
        Serial.println("mDNS: http://" MDNS_NAME ".local");
    } else {
        Serial.println("mDNS FAILED");
    }

    return true;
}

void setup() {
    Serial.begin(115200);
    delay(500);

    // 1. Экран и кнопки
    Wire.begin(OLED_SDA, OLED_SCL);
    buttonsInit();
    irInit();

    // 2. Меню и загрузка
    menuInit();
    menuDrawBoot();

    // 3. Wi-Fi + mDNS + веб-сервер
    Serial.println("Starting WiFi...");
    if (startWifiAP()) {
        webServerStart();
        Serial.println("WiFi Started!");
    }
}

void loop() {
    menuTick();

    if (webServerIsRunning()) {
        webServerTick();
    }
}