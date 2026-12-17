#include "wifi_cfg.h"
#include "config.h"
#include <SD.h>
#include <LittleFS.h>

static WifiConfig currentCfg = { WIFI_SSID, WIFI_PASS, WEB_USER, WEB_PASS };
static const char* CFG_PATH = "/wifi.cfg";

static FS* getFS() {
  if (SD.begin(SD_CS)) { if (SD.exists(CFG_PATH)) return (FS*)&SD; }
  return (FS*)&LittleFS;
}

void wifiCfgLoad() {
  FS* fs = getFS();
  File f = fs->open(CFG_PATH, "r");
  if (!f) return;
  currentCfg.ssid = f.readStringUntil('\n'); currentCfg.ssid.trim();
  currentCfg.pass = f.readStringUntil('\n'); currentCfg.pass.trim();
  currentCfg.user = f.readStringUntil('\n'); currentCfg.user.trim();
  currentCfg.pwd  = f.readStringUntil('\n'); currentCfg.pwd.trim();
  f.close();
}

void wifiCfgSave(const WifiConfig& cfg) {
  currentCfg = cfg;
  FS* fs = getFS();
  File f = fs->open(CFG_PATH, "w");
  if (!f) return;
  f.println(cfg.ssid); f.println(cfg.pass); f.println(cfg.user); f.println(cfg.pwd); f.close();
}

WifiConfig wifiCfgGet() { return currentCfg; }