#pragma once

#include <cstdint>
#include <string>

namespace rf::fmt {

/// "12,480"
std::string number(int64_t n);
/// "87%" or "87.4%"
std::string percent(int value, bool decimals = false);
/// "1h 24m" / "4m 12s" / "38s"
std::string duration(double seconds);
/// "02:31" clock style
std::string clock(double seconds);
/// "Dec 31, 2026"
std::string date(int64_t timeMs);
/// "Dec 31, 14:05"
std::string dateTime(int64_t timeMs);
/// "Dec 31"
std::string shortDate(int64_t timeMs);
/// "14:05"
std::string timeOfDay(int64_t timeMs);
/// "just now", "5m ago", "3h ago", "2d ago" or a short date
std::string relative(int64_t timeMs, int64_t nowMs);
/// local date key "YYYY-MM-DD"
std::string dayKey(int64_t timeMs);
/// "today" / "yesterday" / short date
std::string dayLabel(int64_t timeMs, int64_t nowMs);
/// "S".."SS" style difficulty label
char const* difficultyName(int difficulty);

} // namespace rf::fmt
