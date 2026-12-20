// Browser stand-ins for the board's libraries. Each library header in this
// folder just includes this file.
#pragma once
#include "Arduino.h"

// Wire / SPI: the OLED library only needs the types; web/oled_hw.cpp replaces its bus code.
class TwoWire { public: void begin() {} void setClock(uint32_t) {} };
extern TwoWire Wire;
class SPIClass { public: void begin() {} };
extern SPIClass SPI;

// Bounce2: reads the on-page buttons through digitalRead().
class Bounce {
  int pin = -1;
  bool prev = true, fell_ = false;
 public:
  void attach(int p) { pin = p; }
  void interval(int) {}
  bool update() { bool now = digitalRead(pin); fell_ = prev && !now; prev = now; return fell_; }
  bool fell() { return fell_; }
};

// EEPROM: kept in localStorage.
class EEPROMClass {
  uint8_t data[512];
 public:
  void begin(size_t size);
  bool commit();
  template <typename T> T& get(int addr, T& t) { memcpy(&t, data + addr, sizeof(T)); return t; }
  template <typename T> const T& put(int addr, const T& t) { memcpy(data + addr, &t, sizeof(T)); return t; }
};
extern EEPROMClass EEPROM;

// WiFi: only the calls the sketch makes.
#define WIFI_STA 1
struct ESP8266WiFiClass {
  void mode(int) {}
  void disconnect() {}
  String macAddress();
};
extern ESP8266WiFiClass WiFi;
inline bool wifi_set_channel(uint8_t) { return true; }

// ESP-NOW: BroadcastChannel between browser tabs.
#define ESP_NOW_ROLE_COMBO 3
typedef void (*esp_now_recv_cb_t)(uint8_t* mac, uint8_t* data, uint8_t len);
int esp_now_init();
inline int esp_now_set_self_role(uint8_t) { return 0; }
inline int esp_now_add_peer(uint8_t*, uint8_t, uint8_t, uint8_t*, uint8_t) { return 0; }
int esp_now_register_recv_cb(esp_now_recv_cb_t cb);
int esp_now_send(uint8_t* mac, uint8_t* data, uint8_t len);
