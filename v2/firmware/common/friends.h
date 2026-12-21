// Two Dimers can notice each other. Every 2 seconds each robot sends a tiny "I'm here" message
// over ESP-NOW (a direct radio link between ESP32 chips, no router needed) with its name and mood,
// and it can send events like "let's dance". Both robots must be on the same Wi-Fi channel:
// either both on their own Wi-Fi (no home Wi-Fi set), or both joined to the same home Wi-Fi.
#pragma once
#include <WiFi.h>
#include <esp_now.h>
#include "dimer_config.h"
#include "store.h"

enum FriendEvent { FE_BEACON = 0, FE_HELLO = 1, FE_DANCE = 2, FE_SCARED = 3 };

struct FriendMsg {
  char magic[4];          // "DIMR", so we ignore other ESP-NOW gadgets
  uint8_t event;
  uint8_t mood;
  uint8_t state;
  char name[16];
};

volatile unsigned long friendLastSeenMs = 0;
volatile int friendRssi = 0;             // signal strength: about -40 = very close, -80 = far
volatile int friendEventIn = -1;         // an event the friend sent, waiting to be handled
char friendName[16] = "";
bool friendsOk = false;
const uint8_t FRIEND_BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

void friendsOnReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len != sizeof(FriendMsg)) return;
  FriendMsg m;
  memcpy(&m, data, sizeof(m));
  if (memcmp(m.magic, "DIMR", 4) != 0) return;
  m.name[15] = 0;
  for (char *c = m.name; *c; c++)          // only plain letters, digits, space and - _ (safe on the page)
    if (!isalnum((unsigned char)*c) && *c != ' ' && *c != '-' && *c != '_') *c = '_';
  strlcpy(friendName, m.name, sizeof(friendName));
  friendLastSeenMs = millis();
  if (info && info->rx_ctrl) friendRssi = info->rx_ctrl->rssi;
  if (m.event != FE_BEACON) friendEventIn = m.event;
}

bool friendsBegin() {
  if (esp_now_init() != ESP_OK) return false;
  esp_now_register_recv_cb(friendsOnReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, FRIEND_BROADCAST, 6);
  peer.channel = 0;                       // whatever channel we are on
  peer.ifidx = WIFI_IF_AP;
  peer.encrypt = false;
  friendsOk = esp_now_add_peer(&peer) == ESP_OK;
  return friendsOk;
}

void friendsSend(uint8_t event, uint8_t mood, uint8_t state) {
  if (!friendsOk) return;
  FriendMsg m = {};
  memcpy(m.magic, "DIMR", 4);
  m.event = event; m.mood = mood; m.state = state;
  portENTER_CRITICAL(&cfgTextLock);
  strlcpy(m.name, cfg.name, sizeof(m.name));
  portEXIT_CRITICAL(&cfgTextLock);
  esp_now_send(FRIEND_BROADCAST, (const uint8_t *)&m, sizeof(m));
}

bool friendNearby(unsigned long withinMs = 6000) {
  return friendLastSeenMs != 0 && millis() - friendLastSeenMs < withinMs;
}
