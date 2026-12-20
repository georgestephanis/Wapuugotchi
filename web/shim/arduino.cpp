// Browser implementation of the shim. Every EM_JS call lands in `hw` in web/index.html.
#include <emscripten.h>
#include "libs.h"
#include <SFE_MicroOLED.h>

EM_JS(double, js_millis, (), { return hw.millis(); });
EM_JS(int, js_pin, (int pin), { return hw.pin(pin); });
EM_JS(void, js_tone, (int freq, int ms), { hw.tone(freq, ms); });
EM_JS(void, js_serial_out, (const char* s), { hw.log(UTF8ToString(s)); });
EM_JS(int, js_serial_read, (), { return hw.serialRead(); });
EM_JS(int, js_serial_available, (), { return hw.serialAvailable(); });
EM_JS(void, js_load, (uint8_t* buf, int len), { hw.load(HEAPU8.subarray(buf, buf + len)); });
EM_JS(void, js_save, (const uint8_t* buf, int len), { hw.save(HEAPU8.slice(buf, buf + len)); });
EM_JS(void, js_mac, (uint8_t* buf), { HEAPU8.set(hw.mac, buf); });
EM_JS(void, js_radio_send, (const uint8_t* buf, int len), { hw.radioSend(HEAPU8.slice(buf, buf + len)); });
EM_JS(int, js_radio_recv, (uint8_t* mac, uint8_t* buf, int max), {
  const m = hw.radioRecv();
  if (!m) return -1;
  HEAPU8.set(m.mac, mac);
  HEAPU8.set(m.data.subarray(0, max), buf);
  return Math.min(m.data.length, max);
});
EM_JS(void, js_display, (const uint8_t* buf), { hw.display(HEAPU8.subarray(buf, buf + 384)); });

HardwareSerial Serial;
TwoWire Wire;
SPIClass SPI;
EEPROMClass EEPROM;
ESP8266WiFiClass WiFi;

/* ---------- Time, pins, sound, randomness ---------- */

static esp_now_recv_cb_t radio_cb = nullptr;

// Hand incoming radio packets to the sketch, the way the ESP8266 would from its WiFi task.
static void poll_radio() {
  uint8_t mac[6], buf[250];
  int len;
  while (radio_cb && (len = js_radio_recv(mac, buf, sizeof buf)) >= 0) radio_cb(mac, buf, len);
}

unsigned long millis() { return (unsigned long) js_millis(); }
void delay(unsigned long ms) { emscripten_sleep(ms); poll_radio(); }
void yield() {}
void pinMode(uint8_t, uint8_t) {}
void digitalWrite(uint8_t, uint8_t) {}
int digitalRead(uint8_t pin) { return js_pin(pin); }
void tone(uint8_t, unsigned int freq, unsigned long ms) { js_tone(freq, ms); }
void noTone(uint8_t) {}
uint32_t arduino_entropy() { return (uint32_t) (emscripten_random() * 4294967295.0); }
void randomSeed(unsigned long seed) { srand(seed); }
long random(long max) { return max > 0 ? rand() % max : 0; }
long random(long min, long max) { return min + random(max - min); }

/* ---------- Serial ---------- */

// Buffer to whole lines so the page log isn't one call per character.
size_t HardwareSerial::write(uint8_t c) {
  if (c == '\n') { js_serial_out(line.c_str()); line.clear(); }
  else if (c != '\r') line += (char) c;
  return 1;
}
int HardwareSerial::available() { return js_serial_available(); }
int HardwareSerial::read() { return js_serial_read(); }

/* ---------- EEPROM, WiFi, ESP-NOW ---------- */

void EEPROMClass::begin(size_t) { memset(data, 0xFF, sizeof data); js_load(data, sizeof data); }
bool EEPROMClass::commit() { js_save(data, sizeof data); return true; }

String ESP8266WiFiClass::macAddress() {
  uint8_t m[6];
  char s[18];
  js_mac(m);
  snprintf(s, sizeof s, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return String(s);
}

int esp_now_init() { return 0; }
int esp_now_register_recv_cb(esp_now_recv_cb_t cb) { radio_cb = cb; return 0; }
int esp_now_send(uint8_t*, uint8_t* data, uint8_t len) { js_radio_send(data, len); return 0; }

/* ---------- OLED bus ----------
 * Replaces the SparkFun library's hardware.cpp. The drawing code is the real library;
 * this is a minimal SSD1306: page-address commands pick the page, data fills it, and
 * the frame goes to the canvas once the last page arrives. */

static uint8_t vram[6 * 64];
static uint8_t oled_page = 0;

void MicroOLED::spiSetup(SPIClass&) {}
void MicroOLED::spiTransfer(byte) {}
void MicroOLED::parallelSetup() {}
void MicroOLED::parallelWrite(byte, byte) {}
void MicroOLED::i2cSetup(uint8_t address, TwoWire& port) {
  _i2cPort = &port;
  if (address != I2C_ADDRESS_UNDEFINED) moled_i2c_address = address;
  moled_interface = MOLED_MODE_I2C;
}

void MicroOLED::i2cWrite(byte, byte dc, byte data) {
  if (dc == I2C_COMMAND && (data & 0xF8) == 0xB0) oled_page = data & 7;
}

boolean MicroOLED::i2cWriteMultiple(byte, uint8_t* bytes, size_t n) {
  if (oled_page < 6) memcpy(vram + oled_page * 64, bytes, n > 64 ? 64 : n);
  if (oled_page == 5) js_display(vram);
  return true;
}

/* ---------- Main ---------- */

int main() {
  setup();
  for (;;) {
    loop();
    delay(5);  // ponytail: ~200 loops/s; plenty for buttons and a 600x clock
  }
}
