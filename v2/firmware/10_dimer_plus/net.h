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
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include "esp_http_server.h"
#include "dimer_config.h"
#include "vision.h"
#include "webpage.h"

#ifndef AP_PASSWORD
#define AP_PASSWORD "dimer1234"   // at least 8 characters
#endif

struct NetCommand {
  char name[12];      // e.g. "drive", "say", "dance"
  float a, b;         // numbers that go with it
};

QueueHandle_t netCommands = NULL;
httpd_handle_t netServer = NULL, netStreamServer = NULL;
char netHostname[24] = "dimer";
char netApName[24] = "Dimer";
volatile bool netOtaActive = false;

// The brain fills this in every loop; the page reads it as JSON.
char netStatusJson[700] = "{}";
portMUX_TYPE netStatusLock = portMUX_INITIALIZER_UNLOCKED;
void netSetStatus(const char *json) {
  portENTER_CRITICAL(&netStatusLock);
  strlcpy(netStatusJson, json, sizeof(netStatusJson));
  portEXIT_CRITICAL(&netStatusLock);
}

// Called (by the brain) when a setting changed from the page.
void (*netOnSettingChanged)(const char *key) = NULL;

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
  if (!netQuery(req, "c", c.name, sizeof(c.name))) return netSendJson(req, "{\"ok\":false}");
  if (netQuery(req, "a", v, sizeof(v))) c.a = atof(v);
  if (netQuery(req, "b", v, sizeof(v))) c.b = atof(v);
  bool ok = xQueueSend(netCommands, &c, 0) == pdTRUE;
  return netSendJson(req, ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

// The settings the page can read and change: name, where it lives in cfg, and its kind.
struct NetSetting { const char *key; void *ptr; char kind; int maxLen; };   // kind: i = int, f = float, s = text
NetSetting netSettings[] = {
  {"name", cfg.name, 's', sizeof(cfg.name)},
  {"faceRotation", &cfg.faceRotation, 'i', 0}, {"faceIpsPlugin", &cfg.faceIpsPlugin, 'i', 0},
  {"faceInvert", &cfg.faceInvert, 'i', 0}, {"faceSwapRB", &cfg.faceSwapRB, 'i', 0},
  {"eyeR", &cfg.eyeR, 'i', 0}, {"eyeG", &cfg.eyeG, 'i', 0}, {"eyeB", &cfg.eyeB, 'i', 0},
  {"motLFlip", &cfg.motLFlip, 'i', 0}, {"motRFlip", &cfg.motRFlip, 'i', 0},
  {"driveSpeed", &cfg.driveSpeed, 'i', 0}, {"turnSpeed", &cfg.turnSpeed, 'i', 0},
  {"tiltZeroUs", &cfg.tiltZeroUs, 'i', 0}, {"tiltDirection", &cfg.tiltDirection, 'i', 0},
  {"tiltUsPerDeg", &cfg.tiltUsPerDeg, 'f', 0},
  {"soundVolume", &cfg.soundVolume, 'i', 0}, {"clapLevel", &cfg.clapLevel, 'i', 0},
  {"camFlip", &cfg.camFlip, 'i', 0}, {"camMirror", &cfg.camMirror, 'i', 0},
  {"ballHue", &cfg.ballHue, 'i', 0}, {"darkLevel", &cfg.darkLevel, 'i', 0},
  {"wifiName", cfg.wifiName, 's', sizeof(cfg.wifiName)},
  {"wifiPassword", cfg.wifiPassword, 's', sizeof(cfg.wifiPassword)},
};
const int NET_SETTING_COUNT = sizeof(netSettings) / sizeof(netSettings[0]);

esp_err_t netConfigGet(httpd_req_t *req) {
  String j = "{";
  for (int i = 0; i < NET_SETTING_COUNT; i++) {
    NetSetting &s = netSettings[i];
    if (i) j += ",";
    j += "\""; j += s.key; j += "\":";
    if (s.kind == 'i') j += String(*(int *)s.ptr);
    else if (s.kind == 'f') j += String(*(float *)s.ptr, 2);
    else if (strcmp(s.key, "wifiPassword") == 0) j += "\"\"";      // never show the password
    else { j += "\""; j += (char *)s.ptr; j += "\""; }
  }
  j += "}";
  return netSendJson(req, j.c_str());
}

// /api/set?k=tiltZeroUs&v=1480   (changes it now; /api/cmd?c=save keeps it after switching off)
esp_err_t netConfigSet(httpd_req_t *req) {
  char k[20], v[70];
  if (!netQuery(req, "k", k, sizeof(k)) || !netQuery(req, "v", v, sizeof(v))) return netSendJson(req, "{\"ok\":false}");
  netUrlDecode(v);
  for (int i = 0; i < NET_SETTING_COUNT; i++) {
    NetSetting &s = netSettings[i];
    if (strcmp(s.key, k) != 0) continue;
    if (s.kind == 'i') *(int *)s.ptr = atoi(v);
    else if (s.kind == 'f') *(float *)s.ptr = atof(v);
    else strlcpy((char *)s.ptr, v, s.maxLen);
    NetCommand c = {};                    // tell the brain, so it can apply the change safely
    strlcpy(c.name, "setting", sizeof(c.name));
    c.a = i;
    xQueueSend(netCommands, &c, 0);
    return netSendJson(req, "{\"ok\":true}");
  }
  return netSendJson(req, "{\"ok\":false}");
}

esp_err_t netJpg(httpd_req_t *req) {
  visionStreamClients++;
  unsigned long start = millis();
  while (visionJpegMs == 0 && millis() - start < 1500) vTaskDelay(20);
  uint8_t *copy = NULL;
  size_t len = 0;
  xSemaphoreTake(visionJpegMutex, portMAX_DELAY);
  if (visionJpeg && visionJpegLen) {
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
  unsigned long lastSent = 0;
  esp_err_t res = ESP_OK;
  uint8_t *copy = NULL;
  size_t copyCap = 0;
  while (res == ESP_OK && !netOtaActive) {
    if (visionJpegMs == lastSent) { vTaskDelay(15); continue; }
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
  WiFi.macAddress(mac);
  snprintf(netApName, sizeof(netApName), "%s-%02X%02X", cfg.name, mac[4], mac[5]);
  snprintf(netHostname, sizeof(netHostname), "dimer-%02x%02x", mac[4], mac[5]);

  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(netHostname);
  WiFi.setSleep(false);                   // quicker replies for the joystick
  WiFi.softAP(netApName, AP_PASSWORD, 1);
  if (strlen(cfg.wifiName) > 0) {
    WiFi.begin(cfg.wifiName, cfg.wifiPassword);
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 8000) delay(100);
  }

  MDNS.begin(netHostname);
  MDNS.addService("http", "tcp", 80);

  ArduinoOTA.setHostname(netHostname);
  ArduinoOTA.setPassword(AP_PASSWORD);
  ArduinoOTA.onStart([]() { netOtaActive = true; visionPaused = true; });
  ArduinoOTA.onError([](ota_error_t) { netOtaActive = false; visionPaused = false; });
  ArduinoOTA.begin();

  httpd_config_t conf = HTTPD_DEFAULT_CONFIG();
  conf.server_port = 80;
  conf.ctrl_port = 32768;
  conf.max_uri_handlers = 8;
  conf.stack_size = 6144;
  conf.core_id = 0;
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
  if (httpd_start(&netStreamServer, &sconf) == ESP_OK) netAddPage(netStreamServer, "/stream", netStream);
}

bool netGetCommand(NetCommand &c) {
  return netCommands && xQueueReceive(netCommands, &c, 0) == pdTRUE;
}

void netUpdate() { ArduinoOTA.handle(); }
