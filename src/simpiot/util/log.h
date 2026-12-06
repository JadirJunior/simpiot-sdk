#pragma once

#include <Arduino.h>

namespace simpiot {

enum class LogLevel : uint8_t { Error = 0, Warn, Info, Debug };

// Log da biblioteca. Desligado até alguém chamar setOutput (ou
// iot.setLogger(Serial)).
class Log {
 public:
  static void setOutput(Print* out, LogLevel level = LogLevel::Info) {
    _out = out;
    _level = level;
  }

  static void error(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
  static void warn(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
  static void info(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
  static void debug(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

 private:
  static void write(LogLevel level, const char* fmt, va_list args);
  static Print* _out;
  static LogLevel _level;
};

}  // namespace simpiot
