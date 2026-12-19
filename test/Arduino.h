// Host-side stand-in for Arduino.h so Wapuu.cpp compiles under plain g++.
#pragma once
#include <cstdio>
#include <cstdlib>
struct FakeSerial {
  template <typename... A> void printf( const char* f, A... a ) {}
  void println( const char* s = "" ) {}
};
static FakeSerial Serial;
inline long random( long n ) { return rand() % n; }
