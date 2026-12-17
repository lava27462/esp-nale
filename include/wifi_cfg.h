#pragma once
#include <Arduino.h>
struct WifiConfig { String ssid; String pass; String user; String pwd; };
void wifiCfgLoad();
void wifiCfgSave(const WifiConfig& cfg);
WifiConfig wifiCfgGet();