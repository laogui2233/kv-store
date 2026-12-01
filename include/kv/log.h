#pragma once

#include <cstdio>
#include <string_view>

namespace kv::log {

enum class Level {
    Debug,
    Info,
    Warn,
    Error,
};

inline Level g_level = Level::Info;

inline const char* LevelName(Level level) {
    switch (level) {
    case Level::Debug: return "DEBUG";
    case Level::Info:  return "INFO";
    case Level::Warn:  return "WARN";
    case Level::Error: return "ERROR";
    }
    return "?";
}

inline void SetLevel(Level level) { g_level = level; }

inline void Write(Level level, std::string_view message) {
    if (static_cast<int>(level) < static_cast<int>(g_level)) return;
    std::fprintf(stderr, "[%s] %.*s\n", LevelName(level),
                 static_cast<int>(message.size()), message.data());
}

inline void Error(std::string_view message) { Write(Level::Error, message); }
inline void Info(std::string_view message) { Write(Level::Info, message); }

}  // namespace kv::log
