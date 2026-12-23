// Dimer on Wi-Fi.
//  - Dimer always makes its own Wi-Fi, called "Dimer-XXXX" (password in AP_PASSWORD below).
//    Join it with your phone and open http://192.168.4.1
//  - If cfg.wifiName is set, it also joins your home Wi-Fi; then open http://dimer-xxxx.local
//    (or the address shown on its face at start-up) from any phone or computer at home.
//  - The page shows the camera, a joystick, buttons, live sensor readings and all settings.
//  - Wireless upload: in the Arduino IDE, Tools > Port shows "dimer-xxxx" as a network port.
// The web server runs in its own background tasks. It never moves the robot itself:
// it puts commands in a queue (netCommands) that the brain picks up in its loop.
#pragma once
#include <WiFi.h>
#include "esp_mac.h"
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include "esp_http_server.h"
#include "dimer_v2_pins.h"
#include "dimer_config.h"
#include "vision.h"
#include "webpage.h"

#ifndef AP_PASSWORD
#define AP_PASSWORD "theodor-change-me"   // at least 8 characters
#endif

struct NetCommand {
  char name[12];      // e.g. "drive", "say", "dance"
  float a, b;         // numbers that go with it
 unsigned long atMs; };

QueueHandle_t netCommands = NULL;
volatile bool netStopAsked = false;      // STOP has its own flag: it can never get lost in a full queue
bool netUseHome = true;                  // false: home Wi-Fi missing or too weak at start-up
httpd_handle_t netServer = NULL, netStreamServer = NULL;
char netHostname[24] = "dimer";
char netApName[24] = "Dimer";
volatile bool netOtaActive = false;

// The brain fills this in every loop; the page reads it as JSON.
char netStatusJson[1000] = "{}";
portMUX_TYPE netStatusLock = portMUX_INITIALIZER_UNLOCKED;
void netSetStatus(const char *json) {
  portENTER_CRITICAL(&netStatusLock);
  strlcpy(netStatusJson, json, sizeof(netStatusJson));
  portEXIT_CRITICAL(&netStatusLock);
}

// The brain sets this: it runs the moment a wireless upload starts (to stop the tracks).
void (*netOnOtaStart)() = NULL;

String netIp() {
  if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
  return WiFi.softAPIP().toString();
}

// ---------- small helpers ----------

bool netQuery(httpd_req_t *req, const char *key, char *out, size_t outLen) {
  char q[512];
  if (httpd_req_get_url_query_str(req, q, sizeof(q)) != ESP_OK) return false;
  return httpd_query_key_value(q, key, out, outLen) == ESP_OK;
}

void netUrlDecode(char *s) {                // "%20" -> " ", "+" -> " "
  char *o = s;
  for (char *p = s; *p; p++) {
    if (*p == '+') *o++ = ' ';
    else if (*p == '%' && isxdigit(p[1]) && isxdigit(p[2])) {
      char h[3] = {p[1], p[2], 0};
      *o++ = (char)strtol(h, NULL, 16);
      p += 2;
    } else *o++ = *p;
  }
  *o = 0;
}

esp_err_t netSendJson(httpd_req_t *req, const char *json) {
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  return httpd_resp_sendstr(req, json);
}

// ---------- pages ----------

esp_err_t netPage(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, DIMER_PAGE, HTTPD_RESP_USE_STRLEN);
}

esp_err_t netStatus(httpd_req_t *req) {
  char copy[sizeof(netStatusJson)];
  portENTER_CRITICAL(&netStatusLock);
  strlcpy(copy, netStatusJson, sizeof(copy));
  portEXIT_CRITICAL(&netStatusLock);
  return netSendJson(req, copy);
}

// /api/cmd?c=drive&a=0.5&b=-0.2
esp_err_t netCmd(httpd_req_t *req) {
  NetCommand c = {};
  char v[16];
  if (!netQuery(req, "c", c.name, sizeof(c.name)) || !netCommands) return netSendJson(req, "{\"ok\":false}");
  if (!strcmp(c.name, "stop")) { netStopAsked = true; return netSendJson(req, "{\"ok\":true}"); }
  if (!strcmp(c.name, "setting")) return netSendJson(req, "{\"ok\":false}");   // internal only
  if (netQuery(req, "a", v, sizeof(v))) c.a = atof(v);
  if (netQuery(req, "b", v, sizeof(v))) c.b = atof(v);
  if (!isfinite(c.a) || !isfinite(c.b)) return netSendJson(req, "{\"ok\":false}");
  bool ok = (c.atMs = millis(), xQueueSend(netCommands, &c, 0)) == pdTRUE;
  return netSendJson(req, ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

// The settings the page can read and change: name, where it lives in cfg, and its kind.
// lo / hi: the allowed range. Anything outside it is refused.
struct NetSetting { const char *key; void *ptr; char kind; int maxLen; float lo, hi; };   // kind: i = int, f = float, s = text
NetSetting netSettings[] = {
  {"name", cfg.name, 's', sizeof(cfg.name), 0, 0},
  {"faceRotation", &cfg.faceRotation, 'i', 0, 0, 3}, {"faceIpsPlugin", &cfg.faceIpsPlugin, 'i', 0, 0, 1},
  {"faceInvert", &cfg.faceInvert, 'i', 0, 0, 1}, {"faceSwapRB", &cfg.faceSwapRB, 'i', 0, 0, 1},
  {"eyeR", &cfg.eyeR, 'i', 0, 0, 255}, {"eyeG", &cfg.eyeG, 'i', 0, 0, 255}, {"eyeB", &cfg.eyeB, 'i', 0, 0, 255},
  {"motLFlip", &cfg.motLFlip, 'i', 0, 0, 1}, {"motRFlip", &cfg.motRFlip, 'i', 0, 0, 1},
  {"motLTrim", &cfg.motLTrim, 'i', 0, 50, 150}, {"motRTrim", &cfg.motRTrim, 'i', 0, 50, 150},
  {"driveSpeed", &cfg.driveSpeed, 'i', 0, 0, 255}, {"turnSpeed", &cfg.turnSpeed, 'i', 0, 0, 255},
  {"tiltZeroUs", &cfg.tiltZeroUs, 'i', 0, TILT_SAFE_UP_US, TILT_SAFE_REST_US}, {"tiltDirection", &cfg.tiltDirection, 'i', 0, -1, 1},
  {"tiltUsPerDeg", &cfg.tiltUsPerDeg, 'f', 0, 5, 20},
  {"soundVolume", &cfg.soundVolume, 'i', 0, 0, 10000}, {"clapLevel", &cfg.clapLevel, 'i', 0, 100, 40000},
  {"camFlip", &cfg.camFlip, 'i', 0, 0, 1}, {"camMirror", &cfg.camMirror, 'i', 0, 0, 1},
  {"ballHue", &cfg.ballHue, 'i', 0, 0, 359}, {"darkLevel", &cfg.darkLevel, 'i', 0, 0, 255},
  {"wifiName", cfg.wifiName, 's', sizeof(cfg.wifiName), 0, 0},
  {"wifiPassword", cfg.wifiPassword, 's', sizeof(cfg.wifiPassword), 0, 0},
};
const int NET_SETTING_COUNT = sizeof(netSettings) / sizeof(netSettings[0]);

// Puts text inside "quotes" in JSON safely (a quote or backslash in a Wi-Fi name cannot break the page).
void netJsonString(String &j, const char *t) {
  j += '"';
  for (; *t; t++) {
    if (*t == '"' || *t == '\\') { j += '\\'; j += *t; }
    else if ((unsigned char)*t < 0x20) j += ' ';
    else j += *t;
  }
  j += '"';
}

// Is v a sensible value for setting i? Numbers only, inside the setting's range.
bool netSettingValid(int i, float v) {
  const NetSetting &s = netSettings[i];
  if (!isfinite(v) || v < s.lo || v > s.hi) return false;
  if (s.kind == 'i' && v != (float)(int)v) return false;
  if (!strcmp(s.key, "faceRotation") && v != 1 && v != 3) return false;   // the screen is wide: only 1 and 3 fit
  if (!strcmp(s.key, "tiltDirection") && v == 0) return false;   // must be 1 or -1
  return true;
}

// Called by the brain (never by the web task), so nothing reads a setting while it changes.
bool netApplySetting(int i, float v) {
  if (i < 0 || i >= NET_SETTING_COUNT || netSettings[i].kind == 's' || !netSettingValid(i, v)) return false;
  if (netSettings[i].kind == 'i') *(int *)netSettings[i].ptr = (int)v;
  else *(float *)netSettings[i].ptr = v;
  return true;
}

// After loading saved settings: any number outside its range goes back to its default.
void netCheckLoadedSettings() {
  for (int i = 0; i < NET_SETTING_COUNT; i++) {
    NetSetting &s = netSettings[i];
    if (s.kind == 's') continue;
    float v = s.kind == 'i' ? *(int *)s.ptr : *(float *)s.ptr;
    if (netSettingValid(i, v)) continue;
    size_t offset = (uint8_t *)s.ptr - (uint8_t *)&cfg;
    memcpy(s.ptr, (const uint8_t *)&storeDefaults + offset, s.kind == 'i' ? sizeof(int) : sizeof(float));
    Serial.printf("Saved setting %s was out of range: back to default\n", s.key);
  }
}

esp_err_t netConfigGet(httpd_req_t *req) {
  String j = "{";
  for (int i = 0; i < NET_SETTING_COUNT; i++) {
    NetSetting &s = netSettings[i];
    if (i) j += ",";
    j += "\""; j += s.key; j += "\":";
    if (s.kind == 'i') j += String(*(int *)s.ptr);
    else if (s.kind == 'f') j += String(*(float *)s.ptr, 2);
    else if (strcmp(s.key, "wifiPassword") == 0) j += "\"\"";      // never show the password
    else netJsonString(j, (char *)s.ptr);
  }
  j += "}";
  return netSendJson(req, j.c_str());
}

// /api/set?k=tiltZeroUs&v=1480   (changes it now; /api/cmd?c=save keeps it after switching off)
esp_err_t netConfigSet(httpd_req_t *req) {
  char k[20], v[200];   // v: a password with special signs gets up to 3 times longer in the address
  if (!netQuery(req, "k", k, sizeof(k)) || !netQuery(req, "v", v, sizeof(v))) return netSendJson(req, "{\"ok\":false}");
  netUrlDecode(v);
  for (int i = 0; i < NET_SETTING_COUNT; i++) {
    NetSetting &s = netSettings[i];
    if (strcmp(s.key, k) != 0) continue;
    if (s.kind == 's') {                  // text: only used at start-up, so it is safe to store now
      if (!strcmp(s.key, "name"))         // the name shows on the page and goes to the other Dimer
        for (char *p = v; *p; p++)
          if (!isalnum((unsigned char)*p) && *p != ' ' && *p != '-' && *p != '_') *p = '_';
      if (!strcmp(s.key, "name") && !v[0]) return netSendJson(req, "{\"ok\":false}");   // a name is needed
      portENTER_CRITICAL(&cfgTextLock);   // so a save or a hello to the other Dimer never sees half a text
      strlcpy((char *)s.ptr, v, s.maxLen);
      portEXIT_CRITICAL(&cfgTextLock);
      return netSendJson(req, "{\"ok\":true}");
    }
    char *end;
    float value = strtof(v, &end);
    if (end == v || *end != 0 || !netSettingValid(i, value)) return netSendJson(req, "{\"ok\":false}");
    NetCommand c = {};                    // numbers: the brain changes them itself, between steps
    strlcpy(c.name, "setting", sizeof(c.name));
    c.a = i;
    c.b = value;
    bool ok = netCommands && (c.atMs = millis(), xQueueSend(netCommands, &c, 0)) == pdTRUE;
    return netSendJson(req, ok ? "{\"ok\":true}" : "{\"ok\":false}");
  }
  return netSendJson(req, "{\"ok\":false}");
}

esp_err_t netJpg(httpd_req_t *req) {
  if (!visionOk) { httpd_resp_send_404(req); return ESP_FAIL; }
  visionStreamClients++;
  unsigned long start = millis();          // wait for a picture taken after the request, never an old one
  while ((long)(visionJpegMs - start) <= 0 && millis() - start < 1500) vTaskDelay(20);
  bool fresh = (long)(visionJpegMs - start) > 0;
  uint8_t *copy = NULL;
  size_t len = 0;
  xSemaphoreTake(visionJpegMutex, portMAX_DELAY);
  if (fresh && visionJpeg && visionJpegLen) {
    copy = (uint8_t *)ps_malloc(visionJpegLen);
    if (copy) { memcpy(copy, visionJpeg, visionJpegLen); len = visionJpegLen; }
  }
  xSemaphoreGive(visionJpegMutex);
  visionStreamClients--;
  if (!copy) { httpd_resp_send_500(req); return ESP_FAIL; }
  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  esp_err_t r = httpd_resp_send(req, (const char *)copy, len);
  free(copy);
  return r;
}

// Live camera as a "motion JPEG" stream on port 81: one picture after another.
esp_err_t netStream(httpd_req_t *req) {
  if (!visionOk) { httpd_resp_send_404(req); return ESP_FAIL; }
  httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=dimerframe");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  visionStreamClients++;
  unsigned long lastSent = 0, lastNewMs = millis();
  esp_err_t res = ESP_OK;
  uint8_t *copy = NULL;
  size_t copyCap = 0;
  while (res == ESP_OK && !netOtaActive) {
    if (visionJpegMs == lastSent) {
      if (millis() - lastNewMs > 4000) break;   // the camera stopped: end the stream, the page asks again
      vTaskDelay(15);
      continue;
    }
    lastNewMs = millis();
    size_t len = 0;
    xSemaphoreTake(visionJpegMutex, portMAX_DELAY);
    lastSent = visionJpegMs;
    if (visionJpeg && visionJpegLen) {
      if (visionJpegLen > copyCap) {
        free(copy);
        copyCap = visionJpegLen + 4096;
        copy = (uint8_t *)ps_malloc(copyCap);
        if (!copy) copyCap = 0;
      }
      if (copy) { memcpy(copy, visionJpeg, visionJpegLen); len = visionJpegLen; }
    }
    xSemaphoreGive(visionJpegMutex);
    if (!len) continue;
    char head[96];
    int hl = snprintf(head, sizeof(head), "\r\n--dimerframe\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", (unsigned)len);
    res = httpd_resp_send_chunk(req, head, hl);
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, (const char *)copy, len);
  }
  free(copy);
  visionStreamClients--;
  return res;
}

void netAddPage(httpd_handle_t s, const char *uri, esp_err_t (*fn)(httpd_req_t *)) {
  httpd_uri_t u = {};
  u.uri = uri;
  u.method = HTTP_GET;
  u.handler = fn;
  httpd_register_uri_handler(s, &u);
}

// ---------- start-up ----------

void netBegin() {
  netCommands = xQueueCreate(16, sizeof(NetCommand));

  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);    // works before Wi-Fi is on (WiFi.macAddress gives 00:00 here)
  snprintf(netApName, sizeof(netApName), "%s-%02X%02X", cfg.name[0] ? cfg.name : "Dimer", mac[4], mac[5]);
  snprintf(netHostname, sizeof(netHostname), "dimer-%02x%02x", mac[4], mac[5]);

  // Is the home Wi-Fi strong enough? Looking first, before Dimer's own Wi-Fi starts, keeps the phone's
  // connection steady: joining a weak network would make both of them drop again and again.
  netUseHome = false;
  if (strlen(cfg.wifiName) > 0) {
    WiFi.mode(WIFI_STA);
    int found = WiFi.scanNetworks(), best = -127;
    for (int i = 0; i < found; i++) if (WiFi.SSID(i) == cfg.wifiName) best = max(best, (int)WiFi.RSSI(i));
    WiFi.scanDelete();
    netUseHome = best > -76;
    Serial.printf("Home Wi-Fi signal: %d%s\n", best, netUseHome ? "" : " (missing or too weak: not used until the next start)");
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(netHostname);
  WiFi.setSleep(false);                   // quicker replies for the joystick
  WiFi.softAP(netApName, AP_PASSWORD, 1);
  WiFi.setAutoReconnect(false);           // netUpdate() retries, but never while a phone uses Dimer's own Wi-Fi
  if (netUseHome) {
    WiFi.begin(cfg.wifiName, cfg.wifiPassword);
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 8000) delay(100);
    if (WiFi.status() != WL_CONNECTED) WiFi.disconnect();   // searching on would disturb Dimer's own Wi-Fi
  }

  MDNS.begin(netHostname);
  MDNS.addService("http", "tcp", 80);

  ArduinoOTA.setHostname(netHostname);
  ArduinoOTA.setPassword(AP_PASSWORD);
  ArduinoOTA.setTimeout(8000);            // wait out stalls on slow Wi-Fi (normally it gives up after 1 s)
  ArduinoOTA.onStart([]() {
    netOtaActive = true;
    visionPaused = true;
    if (netOnOtaStart) netOnOtaStart();    // stop the tracks now: the upload blocks the loop
  });
  ArduinoOTA.onError([](ota_error_t e) {
    netOtaActive = false; visionPaused = false;
    Serial.printf("Wireless upload failed (error %d). The old program keeps running\n", (int)e);
  });
  ArduinoOTA.begin();

  httpd_config_t conf = HTTPD_DEFAULT_CONFIG();
  conf.server_port = 80;
  conf.ctrl_port = 32768;
  conf.max_uri_handlers = 8;
  conf.stack_size = 8192;
  conf.core_id = 0;
  conf.recv_wait_timeout = 3;             // a phone that stops answering is dropped after 3 s, not 5
  conf.send_wait_timeout = 3;
  conf.lru_purge_enable = true;           // all connections in use: the oldest one makes room
  if (httpd_start(&netServer, &conf) == ESP_OK) {
    netAddPage(netServer, "/", netPage);
    netAddPage(netServer, "/api/status", netStatus);
    netAddPage(netServer, "/api/cmd", netCmd);
    netAddPage(netServer, "/api/config", netConfigGet);
    netAddPage(netServer, "/api/set", netConfigSet);
    netAddPage(netServer, "/jpg", netJpg);
  }
  httpd_config_t sconf = HTTPD_DEFAULT_CONFIG();
  sconf.server_port = 81;
  sconf.ctrl_port = 32769;
  sconf.max_uri_handlers = 2;
  sconf.stack_size = 6144;
  sconf.core_id = 0;
  sconf.recv_wait_timeout = 3;
  sconf.send_wait_timeout = 3;            // a stuck viewer is dropped after 3 s, so the next one gets the picture
  sconf.lru_purge_enable = true;
  if (httpd_start(&netStreamServer, &sconf) == ESP_OK) netAddPage(netStreamServer, "/stream", netStream);
}

bool netGetCommand(NetCommand &c) {
  return netCommands && xQueueReceive(netCommands, &c, 0) == pdTRUE;
}

// Home Wi-Fi not there? Look again once a minute for 10 s, but only while no phone is on Dimer's own
// Wi-Fi: the XIAO has one radio, and searching makes that connection drop.
void netRetryHome() {
  static unsigned long lastMs = 0;
  static bool trying = false;
  if (!netUseHome || !strlen(cfg.wifiName) || netOtaActive) return;
  unsigned long now = millis();
  static bool gaveUp = false;
  static int weak = 0;
  if (gaveUp) return;
  if (WiFi.status() == WL_CONNECTED) {
    // A very weak home Wi-Fi keeps dropping, and drags Dimer's own Wi-Fi along (one radio, one channel).
    // After 10 s of that, leave it alone until the next start.
    weak = WiFi.RSSI() < -80 ? weak + 1 : 0;
    if (weak >= 20) {
      gaveUp = true;
      WiFi.disconnect();
      Serial.println("Home Wi-Fi too weak: using only Dimer's own Wi-Fi until the next start");
    }
    trying = false; lastMs = now; return;
  }
  bool phone = WiFi.softAPgetStationNum() > 0;
  if (trying && (phone || now - lastMs > 10000)) { WiFi.disconnect(); trying = false; lastMs = now; }
  else if (!trying && !phone && now - lastMs > 60000) { WiFi.begin(cfg.wifiName, cfg.wifiPassword); trying = true; lastMs = now; }
}

void netUpdate() {
  ArduinoOTA.handle();
  static unsigned long checkMs = 0;
  if (millis() - checkMs > 500) { checkMs = millis(); netRetryHome(); }
}
