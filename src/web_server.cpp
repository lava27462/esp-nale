#include "web_server.h"
#include "config.h"
#include "buttons.h"
#include "menu.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include <FS.h>
#include <esp_system.h>
#include <vector>

#include "webui_html.h"

static WebServer server(80);

static bool running = false;
static bool sdReady = false;

static String webSessionToken;

static File uploadFile;
static bool uploadFailed = false;
static bool uploadSdMissing = false;
static String uploadTargetPath;

// =====================================================
// AUTHENTICATION
// =====================================================

static bool sessionValid() {
  if (webSessionToken.length() == 0) {
    return false;
  }

  String cookie = server.header("Cookie");
  String needle = "ESPNALE_SESSION=" + webSessionToken;

  return cookie.indexOf(needle) >= 0;
}

static bool requireSession() {
  if (sessionValid()) {
    return true;
  }

  server.send(
    401,
    "application/json",
    "{\"error\":\"Authentication required\"}"
  );

  return false;
}

// =====================================================
// FILESYSTEM HELPERS
// =====================================================

static bool isSD(const String& fsType) {
  return fsType.equalsIgnoreCase("sd");
}

static fs::FS* getFS(const String& fsType) {
  if (isSD(fsType)) {

    if (!sdReady) {
      SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
      sdReady = SD.begin(SD_CS, SPI);
    }

    if (!sdReady) {
      return nullptr;
    }

    if (SD.cardType() == CARD_NONE) {
      sdReady = false;
      return nullptr;
    }

    return &SD;
  }

  return &LittleFS;
}

static String cleanPath(String path) {
  path.replace('\\', '/');

  if (path.length() == 0) {
    return "/";
  }

  if (!path.startsWith("/")) {
    path = "/" + path;
  }

  String result;
  result.reserve(path.length());

  bool previousSlash = false;

  for (size_t i = 0; i < path.length(); i++) {
    char c = path[i];

    if (c == '/') {
      if (!previousSlash) {
        result += c;
      }

      previousSlash = true;
    } else {
      result += c;
      previousSlash = false;
    }
  }

  int start = 0;

  while (start < result.length()) {
    int end = result.indexOf('/', start);

    if (end < 0) {
      end = result.length();
    }

    String part = result.substring(start, end);

    if (part == "." || part == "..") {
      return "";
    }

    start = end + 1;
  }

  if (result.length() > 1 && result.endsWith("/")) {
    result.remove(result.length() - 1);
  }

  return result;
}

static String jsonEscape(const String& value) {
  String out;
  out.reserve(value.length() + 8);

  for (size_t i = 0; i < value.length(); i++) {
    const char c = value[i];

    switch (c) {
      case '"':
        out += "\\\"";
        break;

      case '\\':
        out += "\\\\";
        break;

      case '\n':
        out += "\\n";
        break;

      case '\r':
        out += "\\r";
        break;

      case '\t':
        out += "\\t";
        break;

      default:
        if ((uint8_t)c >= 0x20) {
          out += c;
        }
        break;
    }
  }

  return out;
}

static String baseName(const String& path) {
  int slash = path.lastIndexOf('/');

  if (slash >= 0) {
    return path.substring(slash + 1);
  }

  return path;
}

struct DeleteEntry {
  String path;
  bool isDirectory;
};

static bool removeRecursive(fs::FS& fs, const String& rawPath) {
  String path = cleanPath(rawPath);

  // Never allow recursive deletion of a filesystem root.
  if (path.length() == 0 || path == "/") {
    return false;
  }

  File entry = fs.open(path);

  if (!entry) {
    return false;
  }

  if (!entry.isDirectory()) {
    entry.close();
    return fs.remove(path);
  }

  // First collect the children and close their handles. Removing entries while
  // iterating an open directory can invalidate the directory iterator on some
  // filesystem implementations.
  std::vector<DeleteEntry> children;

  File child = entry.openNextFile();

  while (child) {
    String childName = baseName(String(child.name()));
    bool isDir = child.isDirectory();
    child.close();

    if (childName.length() == 0 || childName == "." || childName == "..") {
      entry.close();
      return false;
    }

    DeleteEntry item;
    item.path = path;
    if (!item.path.endsWith("/")) {
      item.path += "/";
    }
    item.path += childName;
    item.isDirectory = isDir;

    children.push_back(item);
    child = entry.openNextFile();
  }

  entry.close();

  // Delete only after enumeration has completed.
  for (const DeleteEntry& item : children) {
    bool ok = item.isDirectory
      ? removeRecursive(fs, item.path)
      : fs.remove(item.path);

    if (!ok) {
      return false;
    }
  }

  return fs.rmdir(path);
}

static String formatBytes(uint64_t bytes) {
  if (bytes < 1024ULL) {
    return String((uint32_t)bytes) + " B";
  }

  if (bytes < 1024ULL * 1024ULL) {
    return String((float)bytes / 1024.0f, 1) + " KB";
  }

  return String(
    (float)bytes / (1024.0f * 1024.0f),
    1
  ) + " MB";
}

// Возвращает отдельную ошибку для отсутствующей SD-карты.
static void sendFsError(const String& fsType) {
  if (isSD(fsType)) {
    server.send(
      503,
      "application/json",
      "{\"error\":\"SD_CARD_NOT_FOUND\"}"
    );
  } else {
    server.send(
      500,
      "application/json",
      "{\"error\":\"Filesystem unavailable\"}"
    );
  }
}

static bool getRequestedPath(String& path) {
  path = cleanPath(server.arg("name"));

  return path.length() > 0;
}

// =====================================================
// API: FILE LIST
// =====================================================

static void handleList() {
  String fsType = server.arg("fs");

  if (fsType.length() == 0) {
    fsType = "lfs";
  }

  fs::FS* fs = getFS(fsType);

  if (!fs) {
    sendFsError(fsType);
    return;
  }

  String folder = cleanPath(server.arg("path"));

  if (folder.length() == 0) {
    server.send(
      400,
      "application/json",
      "{\"error\":\"Invalid path\"}"
    );
    return;
  }

  File dir = fs->open(folder);

  if (!dir || !dir.isDirectory()) {
    if (dir) {
      dir.close();
    }

    server.send(
      404,
      "application/json",
      "{\"error\":\"Directory not found\"}"
    );

    return;
  }

  String json = "{\"files\":[";
  bool first = true;

  File file = dir.openNextFile();

  while (file) {
    String fullName = String(file.name());
    String name = baseName(fullName);

    bool isDir = file.isDirectory();
    size_t size = isDir ? 0 : file.size();

    if (!first) {
      json += ",";
    }

    first = false;

    json += "{\"name\":\"";
    json += jsonEscape(name);
    json += "\",";

    json += "\"path\":\"";
    json += jsonEscape(fullName);
    json += "\",";

    json += "\"isDir\":";
    json += isDir ? "true" : "false";

    json += ",\"size\":";
    json += String((uint32_t)size);

    json += "}";

    file.close();

    file = dir.openNextFile();
  }

  dir.close();

  json += "]}";

  server.send(
    200,
    "application/json; charset=utf-8",
    json
  );
}

// =====================================================
// API: READ FILE
// =====================================================

static void handleRead() {
  String fsType = server.arg("fs");

  if (fsType.length() == 0) {
    fsType = "lfs";
  }

  String path;

  if (!getRequestedPath(path)) {
    server.send(400, "text/plain", "Invalid path");
    return;
  }

  fs::FS* fs = getFS(fsType);

  if (!fs) {
    sendFsError(fsType);
    return;
  }

  File file = fs->open(path, FILE_READ);

  if (!file || file.isDirectory()) {
    if (file) {
      file.close();
    }

    server.send(404, "text/plain", "File not found");
    return;
  }

  String content = file.readString();

  file.close();

  server.sendHeader("Cache-Control", "no-store");

  server.send(
    200,
    "text/plain; charset=utf-8",
    content
  );
}

// =====================================================
// API: WRITE FILE
// =====================================================

static void handleWrite() {
  String fsType = server.arg("fs");

  if (fsType.length() == 0) {
    fsType = "lfs";
  }

  String path;

  if (!getRequestedPath(path) || path == "/") {
    server.send(400, "text/plain", "Invalid file path");
    return;
  }

  fs::FS* fs = getFS(fsType);

  if (!fs) {
    sendFsError(fsType);
    return;
  }

  File file = fs->open(path, FILE_WRITE);

  if (!file) {
    server.send(
      500,
      "text/plain",
      "Cannot open file for writing"
    );
    return;
  }

  String body = server.arg("body");

  size_t written = file.print(body);

  file.close();

  if (written == 0 && body.length() != 0) {
    server.send(500, "text/plain", "Write failed");
    return;
  }

  server.send(200, "text/plain", "OK");
}

// =====================================================
// API: CREATE DIRECTORY
// =====================================================

static void handleMkdir() {
  String fsType = server.arg("fs");

  if (fsType.length() == 0) {
    fsType = "lfs";
  }

  String path;

  if (!getRequestedPath(path) || path == "/") {
    server.send(400, "text/plain", "Invalid directory path");
    return;
  }

  fs::FS* fs = getFS(fsType);

  if (!fs) {
    sendFsError(fsType);
    return;
  }

  if (fs->exists(path)) {
    server.send(409, "text/plain", "Path already exists");
    return;
  }

  bool ok = fs->mkdir(path);

  server.send(
    ok ? 200 : 500,
    "text/plain",
    ok ? "OK" : "Cannot create directory"
  );
}

// =====================================================
// API: DELETE FILE / DIRECTORY
// =====================================================

static void handleDelete() {
  String fsType = server.arg("fs");

  if (fsType.length() == 0) {
    fsType = "lfs";
  }

  String path;

  if (!getRequestedPath(path) || path == "/") {
    server.send(400, "text/plain", "Invalid path");
    return;
  }

  fs::FS* fs = getFS(fsType);

  if (!fs) {
    sendFsError(fsType);
    return;
  }

  if (!fs->exists(path)) {
    server.send(404, "text/plain", "Path not found");
    return;
  }

  bool ok = removeRecursive(*fs, path);

  server.send(
    ok ? 200 : 500,
    "text/plain",
    ok ? "OK" : "Delete failed"
  );
}

// =====================================================
// API: RENAME
// =====================================================

static void handleRename() {
  String fsType = server.arg("fs");

  if (fsType.length() == 0) {
    fsType = "lfs";
  }

  String oldName = cleanPath(server.arg("oldName"));
  String newName = cleanPath(server.arg("newName"));

  if (oldName.length() == 0 ||
      newName.length() == 0 ||
      oldName == "/" ||
      newName == "/") {

    server.send(400, "text/plain", "Invalid path");
    return;
  }

  fs::FS* fs = getFS(fsType);

  if (!fs) {
    sendFsError(fsType);
    return;
  }

  if (!fs->exists(oldName)) {
    server.send(404, "text/plain", "Source not found");
    return;
  }

  if (fs->exists(newName)) {
    server.send(409, "text/plain", "Destination already exists");
    return;
  }

  bool ok = fs->rename(oldName, newName);

  server.send(
    ok ? 200 : 500,
    "text/plain",
    ok ? "OK" : "Rename failed"
  );
}

// =====================================================
// API: DOWNLOAD
// =====================================================

static String contentTypeFor(const String& path) {
  String p = path;
  p.toLowerCase();

  if (p.endsWith(".html") || p.endsWith(".htm")) {
    return "text/html";
  }

  if (p.endsWith(".css")) {
    return "text/css";
  }

  if (p.endsWith(".js")) {
    return "application/javascript";
  }

  if (p.endsWith(".json")) {
    return "application/json";
  }

  if (p.endsWith(".txt") ||
      p.endsWith(".log") ||
      p.endsWith(".csv")) {
    return "text/plain";
  }

  if (p.endsWith(".png")) {
    return "image/png";
  }

  if (p.endsWith(".jpg") || p.endsWith(".jpeg")) {
    return "image/jpeg";
  }

  if (p.endsWith(".gif")) {
    return "image/gif";
  }

  if (p.endsWith(".svg")) {
    return "image/svg+xml";
  }

  if (p.endsWith(".pdf")) {
    return "application/pdf";
  }

  if (p.endsWith(".mp3")) {
    return "audio/mpeg";
  }

  if (p.endsWith(".wav")) {
    return "audio/wav";
  }

  return "application/octet-stream";
}

static void handleDownload() {
  String fsType = server.arg("fs");

  if (fsType.length() == 0) {
    fsType = "lfs";
  }

  String path;

  if (!getRequestedPath(path)) {
    server.send(400, "text/plain", "Invalid path");
    return;
  }

  fs::FS* fs = getFS(fsType);

  if (!fs) {
    sendFsError(fsType);
    return;
  }

  File file = fs->open(path, FILE_READ);

  if (!file || file.isDirectory()) {
    if (file) {
      file.close();
    }

    server.send(404, "text/plain", "File not found");
    return;
  }

  server.sendHeader(
    "Content-Disposition",
    "attachment; filename=\"" + baseName(path) + "\""
  );

  server.streamFile(file, contentTypeFor(path));

  file.close();
}

// =====================================================
// API: SYSTEM INFO
// =====================================================

static void handleInfo() {
  uint64_t sdTotal = 0;
  uint64_t sdUsed = 0;

  uint64_t lfsTotal = LittleFS.totalBytes();
  uint64_t lfsUsed = LittleFS.usedBytes();

  fs::FS* sd = getFS("sd");

  bool sdPresent = (sd != nullptr);

  if (sdPresent) {
    sdTotal = SD.totalBytes();
    sdUsed = SD.usedBytes();
  }

  String json = "{";

  json += "\"version\":\"ESP-NALE\",";

  json += "\"sd\":{";

  json += "\"present\":";
  json += sdPresent ? "true" : "false";
  json += ",";

  json += "\"used\":\"";
  json += jsonEscape(formatBytes(sdUsed));
  json += "\",";

  json += "\"total\":\"";
  json += jsonEscape(formatBytes(sdTotal));
  json += "\"";

  json += "},";

  json += "\"lfs\":{";

  json += "\"used\":\"";
  json += jsonEscape(formatBytes(lfsUsed));
  json += "\",";

  json += "\"total\":\"";
  json += jsonEscape(formatBytes(lfsTotal));
  json += "\"";

  json += "}";

  json += "}";

  server.send(
    200,
    "application/json",
    json
  );
}

// =====================================================
// UPLOAD HELPERS
// =====================================================

static bool makeParentDirectories(
  fs::FS& fs,
  const String& fullPath
) {
  int slash = fullPath.lastIndexOf('/');

  if (slash <= 0) {
    return true;
  }

  String parent = fullPath.substring(0, slash);

  String current;

  int pos = 1;

  while (pos <= parent.length()) {
    int next = parent.indexOf('/', pos);

    if (next < 0) {
      next = parent.length();
    }

    String part = parent.substring(pos, next);

    if (part.length()) {
      current += "/" + part;

      if (!fs.exists(current) && !fs.mkdir(current)) {
        return false;
      }
    }

    pos = next + 1;
  }

  return true;
}

// =====================================================
// API: UPLOAD STREAM
// =====================================================

static void handleUploadStream() {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    uploadFailed = false;
    uploadSdMissing = false;

    uploadFile = File();

    String fsType = server.arg("fs");

    if (fsType.length() == 0) {
      fsType = "lfs";
    }

    fs::FS* fs = getFS(fsType);

    String folder = cleanPath(server.arg("path"));

    if (folder.length() == 0) {
      folder = "/";
    }

    String filename = upload.filename;

    filename.replace('\\', '/');

    while (filename.startsWith("/")) {
      filename.remove(0, 1);
    }

    if (!fs) {
      uploadFailed = true;
      uploadSdMissing = isSD(fsType);
      return;
    }

    if (filename.length() == 0) {
      uploadFailed = true;
      return;
    }

    uploadTargetPath = folder == "/"
      ? "/" + filename
      : folder + "/" + filename;

    uploadTargetPath = cleanPath(uploadTargetPath);

    if (uploadTargetPath.length() == 0 ||
        uploadTargetPath == "/" ||
        !makeParentDirectories(*fs, uploadTargetPath)) {

      uploadFailed = true;
      return;
    }

    uploadFile = fs->open(uploadTargetPath, FILE_WRITE);

    if (!uploadFile) {
      uploadFailed = true;
    }
  }

  else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!uploadFailed && uploadFile) {
      size_t written = uploadFile.write(
        upload.buf,
        upload.currentSize
      );

      if (written != upload.currentSize) {
        uploadFailed = true;
      }
    }
  }

  else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) {
      uploadFile.close();
    }
  }

  else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (uploadFile) {
      uploadFile.close();
    }

    uploadFailed = true;
  }
}

// =====================================================
// API: UPLOAD COMPLETE
// =====================================================

static void handleUploadComplete() {
  if (uploadFile) {
    uploadFile.close();
  }

  if (uploadSdMissing) {
    server.send(
      503,
      "application/json",
      "{\"error\":\"SD_CARD_NOT_FOUND\"}"
    );

    return;
  }

  if (uploadFailed) {
    server.send(500, "text/plain", "Upload failed");
  } else {
    server.send(200, "text/plain", "OK");
  }
}

// =====================================================
// SERVER START
// =====================================================

void webServerStart() {
  if (running) {
    return;
  }

  if (!LittleFS.begin(false)) {
    Serial.println("[WEB] LittleFS mount failed");
  }

  // Главная страница WebUI.
  server.on("/", HTTP_GET, []() {
    server.send_P(
      200,
      "text/html; charset=utf-8",
      index_html
    );
  });

  // LOGIN.
  server.on("/api/login", HTTP_POST, []() {
    String username = server.arg("username");
    String password = server.arg("password");

    if (username != WEB_USER || password != WEB_PASS) {
      server.send(
        401,
        "text/plain",
        "Invalid username or password"
      );

      return;
    }

    webSessionToken =
      String((uint32_t)esp_random(), HEX) +
      String((uint32_t)esp_random(), HEX);

    server.sendHeader(
      "Set-Cookie",
      "ESPNALE_SESSION=" + webSessionToken +
      "; Path=/; HttpOnly; SameSite=Strict"
    );

    server.send(200, "text/plain", "OK");
  });

  // SESSION CHECK.
  server.on("/api/session", HTTP_GET, []() {
    if (!requireSession()) {
      return;
    }

    server.send(200, "text/plain", "OK");
  });

  // LOGOUT.
  server.on("/api/logout", HTTP_POST, []() {
    webSessionToken = "";

    server.sendHeader(
      "Set-Cookie",
      "ESPNALE_SESSION=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict"
    );

    server.send(200, "text/plain", "OK");
  });

  // EXIT.
  server.on("/api/exit", HTTP_GET, []() {
    if (!requireSession()) {
      return;
    }

    webExitFlag = true;

    server.send(200, "text/plain", "OK");
  });

  // BUTTONS.
  server.on("/api/press", HTTP_GET, []() {
    if (!requireSession()) {
      return;
    }

    String btn = server.arg("btn");

    if (btn == "UP") {
      webBtnPress = B_UP;
    }
    else if (btn == "DOWN") {
      webBtnPress = B_DOWN;
    }
    else if (btn == "LEFT") {
      webBtnPress = B_LEFT;
    }
    else if (btn == "RIGHT") {
      webBtnPress = B_RIGHT;
    }
    else if (btn == "OK") {
      webBtnPress = B_OK;
    }
    else {
      server.send(400, "text/plain", "Unknown button");
      return;
    }

    server.send(200, "text/plain", "OK");
  });

  // FILESYSTEM API.
  server.on("/api/list", HTTP_GET, []() {
    if (requireSession()) {
      handleList();
    }
  });

  server.on("/api/read", HTTP_GET, []() {
    if (requireSession()) {
      handleRead();
    }
  });

  server.on("/api/write", HTTP_POST, []() {
    if (requireSession()) {
      handleWrite();
    }
  });

  server.on("/api/mkdir", HTTP_POST, []() {
    if (requireSession()) {
      handleMkdir();
    }
  });

  server.on("/api/delete", HTTP_POST, []() {
    if (requireSession()) {
      handleDelete();
    }
  });

  server.on("/api/rename", HTTP_POST, []() {
    if (requireSession()) {
      handleRename();
    }
  });

  server.on("/api/download", HTTP_GET, []() {
    if (requireSession()) {
      handleDownload();
    }
  });

  server.on("/api/info", HTTP_GET, []() {
    if (requireSession()) {
      handleInfo();
    }
  });

  // UPLOAD.
  server.on(
    "/api/upload",
    HTTP_POST,

    []() {
      if (requireSession()) {
        handleUploadComplete();
      }
    },

    []() {
      if (requireSession()) {
        handleUploadStream();
      }
    }
  );

  // OLED SCREEN.
  server.on("/api/screen", HTTP_GET, []() {
    if (!requireSession()) {
      return;
    }

    const uint8_t* frame = menuGetFrameBuffer();

    if (!frame) {
      server.send(
        500,
        "text/plain",
        "OLED framebuffer unavailable"
      );

      return;
    }

    server.setContentLength(1024);

    server.send(
      200,
      "application/octet-stream",
      ""
    );

    server.client().write(frame, 1024);
  });

  // CREDENTIALS.
  server.on("/api/credentials", HTTP_POST, []() {
    if (!requireSession()) {
      return;
    }

    server.send(
      501,
      "text/plain",
      "Changing WebUI credentials is not implemented"
    );
  });

  // REBOOT.
  server.on("/api/reboot", HTTP_POST, []() {
    if (!requireSession()) {
      return;
    }

    server.send(200, "text/plain", "Restarting");

    delay(250);

    ESP.restart();
  });

  // UNKNOWN ROUTES.
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });

  // COOKIE HEADER.
  const char* headerKeys[] = {
    "Cookie"
  };

  server.collectHeaders(headerKeys, 1);

  // START SERVER.
  server.begin();

  running = true;

  Serial.println("[WEB] Server started");
}

// =====================================================
// SERVER TICK
// =====================================================

void webServerTick() {
  if (running) {
    server.handleClient();
  }
}

// =====================================================
// SERVER STOP
// =====================================================

void webServerStop() {
  if (running) {
    server.stop();

    if (uploadFile) {
      uploadFile.close();
    }

    webSessionToken = "";

    uploadFailed = false;
    uploadSdMissing = false;

    running = false;

    Serial.println("[WEB] Server stopped");
  }
}

// =====================================================
// SERVER STATUS
// =====================================================

bool webServerIsRunning() {
  return running;
}