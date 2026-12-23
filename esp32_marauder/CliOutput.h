#pragma once

#ifndef CliOutput_h
#define CliOutput_h

#include <Arduino.h>
#include <stdarg.h>

// Serial-like sink used by CommandLine.cpp so the web console can capture
// command output while everything still goes to the USB serial port.
class CliOutput : public Print {
  private:
    bool capturing = false;
    String capture_buf;
    static const size_t CAPTURE_LIMIT = 6000;

  public:
    size_t write(uint8_t c) override {
      if (capturing && capture_buf.length() < CAPTURE_LIMIT)
        capture_buf += (char)c;
      return Serial.write(c);
    }

    size_t write(const uint8_t *buffer, size_t size) override {
      if (capturing && size > 0) {
        size_t room = capture_buf.length() < CAPTURE_LIMIT
                        ? CAPTURE_LIMIT - capture_buf.length()
                        : 0;
        if (room > 0)
          capture_buf.concat((const char *)buffer, size < room ? size : room);
      }
      return Serial.write(buffer, size);
    }

    size_t printf(const char *format, ...) {
      char tmp[256];
      va_list args;
      va_start(args, format);
      int n = vsnprintf(tmp, sizeof(tmp), format, args);
      va_end(args);
      if (n <= 0)
        return 0;
      size_t len = (size_t)n < sizeof(tmp) ? (size_t)n : sizeof(tmp) - 1;
      return write((const uint8_t *)tmp, len);
    }

    int available() {
      return Serial.available();
    }

    String readStringUntil(char terminator) {
      return Serial.readStringUntil(terminator);
    }

    void beginCapture() {
      capture_buf = "";
      capturing = true;
    }

    String endCapture() {
      capturing = false;
      String out = capture_buf;
      capture_buf = "";
      return out;
    }
};

extern CliOutput cli_serial;

#endif
