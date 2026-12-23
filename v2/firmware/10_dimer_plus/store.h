// Keeps Dimer's settings (cfg) in the XIAO's own memory, so they survive switching off.
// The phone page changes cfg and calls storeSave(). storeReset() goes back to dimer_settings.h.
#pragma once
#include <Preferences.h>
#include "dimer_config.h"

Preferences storePrefs;
const DimerConfig storeDefaults = cfg;   // the values from dimer_settings.h, before anything is loaded

// The web page changes the texts in cfg (name, Wi-Fi) from its own task. This lock keeps a save, or a
// hello to the other Dimer, from reading a text while it is half written.
portMUX_TYPE cfgTextLock = portMUX_INITIALIZER_UNLOCKED;

#define STORE_VERSION 4   // raise this by 1 whenever DimerConfig changes

void storeLoad() {
  storePrefs.begin("dimer", true);
  // Only load settings saved by this same version of the settings list (the version number
  // goes up whenever DimerConfig changes), so old numbers never land in the wrong places.
  if (storePrefs.getUChar("ver", 0) == STORE_VERSION &&
      storePrefs.getBytesLength("cfg") == sizeof(DimerConfig)) storePrefs.getBytes("cfg", &cfg, sizeof(DimerConfig));
  storePrefs.end();
}

void storeSave() {
  static DimerConfig copy;
  portENTER_CRITICAL(&cfgTextLock);
  copy = cfg;
  portEXIT_CRITICAL(&cfgTextLock);
  storePrefs.begin("dimer", false);
  storePrefs.putBytes("cfg", &copy, sizeof(DimerConfig));
  storePrefs.putUChar("ver", STORE_VERSION);
  storePrefs.end();
}

void storeReset() {
  cfg = storeDefaults;
  storePrefs.begin("dimer", false);
  storePrefs.clear();
  storePrefs.end();
}
