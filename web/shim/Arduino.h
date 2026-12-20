// Just enough of the Arduino / ESP8266 API to run Wapuugotchi in a browser.
// The hardware lives in JavaScript (see web/index.html, `hw`).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <string>

typedef bool boolean;
typedef uint8_t byte;

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define D5 14
#define D6 12
#define D7 13
#define D8 15
#define DEC 10
#define F(s) (s)
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define pgm_read_word(p) (*(const uint16_t*)(p))
#define RANDOM_REG32 ((uint32_t) arduino_entropy())
#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
#endif

uint32_t arduino_entropy();
unsigned long millis();
void delay(unsigned long ms);
void yield();
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t val);
int digitalRead(uint8_t pin);
void tone(uint8_t pin, unsigned int freq, unsigned long ms = 0);
void noTone(uint8_t pin);
long random(long max);
long random(long min, long max);
void randomSeed(unsigned long seed);

class String {
 public:
  std::string s;
  String(const char* c = "") : s(c ? c : "") {}
  String(const std::string& x) : s(x) {}
  String(char c) : s(1, c) {}
  String(int n) : s(std::to_string(n)) {}
  String(unsigned int n) : s(std::to_string(n)) {}
  String(long n) : s(std::to_string(n)) {}
  String(unsigned long n) : s(std::to_string(n)) {}
  unsigned int length() const { return s.size(); }
  const char* c_str() const { return s.c_str(); }
  String& operator+=(const String& o) { s += o.s; return *this; }
  friend String operator+(const String& a, const String& b) { return String(a.s + b.s); }
  bool operator==(const String& o) const { return s == o.s; }
};

class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t c) = 0;
  size_t write(const char* str) { size_t n = 0; while (*str) n += write((uint8_t) *str++); return n; }
  size_t print(const char* str) { return write(str); }
  size_t print(const String& str) { return write(str.c_str()); }
  size_t print(char c) { return write((uint8_t) c); }
  size_t print(int n) { return print(String(n)); }
  size_t print(unsigned int n) { return print(String(n)); }
  size_t print(long n) { return print(String(n)); }
  size_t print(unsigned long n) { return print(String(n)); }
  size_t print(double d) { char b[32]; snprintf(b, sizeof b, "%.2f", d); return print(b); }
  size_t println() { return write('\n'); }
  template <typename T> size_t println(T v) { size_t n = print(v); return n + println(); }
  size_t printf(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    return print(buf);
  }
};

class Stream : public Print {
 public:
  virtual int available() { return 0; }
  virtual int read() { return -1; }
};

class HardwareSerial : public Stream {
  std::string line;
 public:
  void begin(unsigned long) {}
  size_t write(uint8_t c) override;
  int available() override;
  int read() override;
  using Print::write;
};
extern HardwareSerial Serial;

// Defined by the sketch.
void setup();
void loop();
