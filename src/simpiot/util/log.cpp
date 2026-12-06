#include "log.h"

#include <stdarg.h>

namespace simpiot {

Print* Log::_out = nullptr;
LogLevel Log::_level = LogLevel::Info;

void Log::write(LogLevel level, const char* fmt, va_list args) {
  if (!_out || level > _level) return;
  static const char* const TAGS[] = {"ERRO", "AVISO", "INFO", "DEBUG"};
  char line[192];
  vsnprintf(line, sizeof(line), fmt, args);
  _out->printf("[SimpIoT][%s] %s\n", TAGS[(int)level], line);
}

#define SIMPIOT_LOG_FN(name, level)       \
  void Log::name(const char* fmt, ...) {  \
    va_list args;                         \
    va_start(args, fmt);                  \
    write(level, fmt, args);              \
    va_end(args);                         \
  }

SIMPIOT_LOG_FN(error, LogLevel::Error)
SIMPIOT_LOG_FN(warn, LogLevel::Warn)
SIMPIOT_LOG_FN(info, LogLevel::Info)
SIMPIOT_LOG_FN(debug, LogLevel::Debug)

#undef SIMPIOT_LOG_FN

}  // namespace simpiot
