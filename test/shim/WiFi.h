#pragma once

/*
 * mqtt.cpp includes <WiFi.h> for one thing: the signal strength it logs when
 * the MQTT session drops on a live WiFi link. The connection itself is managed
 * in basics.cpp. The value is fixed - no test asserts on log text.
 */

#include <cstdint>

struct FakeWiFi {
  int8_t RSSI() const { return -60; }
};
inline FakeWiFi WiFi;
