// Minimaler Ersatz fuer Arduino.h, damit ansicht.cpp auf dem Rechner laeuft
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#ifndef ARDUINO
#define ARDUINO 100
#endif
#define PROGMEM
using std::max;
using std::min;
typedef bool boolean;
class __FlashStringHelper;
#define radians(d) ((d) * 0.017453292519943295f)
#define strlen_P strlen

class String {
public:
    String() {}
    String(const char *s) : s_(s ? s : "") {}
    String &operator+=(char c) { s_ += c; return *this; }
    String &operator+=(const char *c) { s_ += c; return *this; }
    unsigned length() const { return s_.size(); }
    const char *c_str() const { return s_.c_str(); }
private:
    std::string s_;
};
#include "Print.h"
