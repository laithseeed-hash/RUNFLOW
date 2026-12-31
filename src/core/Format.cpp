#include "Format.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

namespace rf::fmt {

using i64 = int64_t;

std::string number(int64_t n) {
    bool neg = n < 0;
    if (neg) n = -n;
    std::string digits = std::to_string(n);
    std::string out;
    int count = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        if (count && count % 3 == 0) out.push_back(',');
        out.push_back(*it);
        ++count;
    }
    if (neg) out.push_back('-');
    std::reverse(out.begin(), out.end());
    return out;
}

std::string percent(int value, bool decimals) {
    if (decimals) {
        char buf[24];
        std::snprintf(buf, sizeof(buf), "%.1f%%", static_cast<double>(value));
        return buf;
    }
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d%%", value);
    return buf;
}

std::string duration(double seconds) {
    if (!(seconds > 0.0)) return "0s";
    int64_t total = static_cast<int64_t>(seconds + 0.5);
    int64_t h = total / 3600;
    int64_t m = (total % 3600) / 60;
    int64_t s = total % 60;
    char buf[40];
    if (h > 0) {
        std::snprintf(buf, sizeof(buf), "%lldh %lldm", static_cast<long long>(h), static_cast<long long>(m));
    } else if (m > 0) {
        std::snprintf(buf, sizeof(buf), "%lldm %llds", static_cast<long long>(m), static_cast<long long>(s));
    } else {
        std::snprintf(buf, sizeof(buf), "%llds", static_cast<long long>(s));
    }
    return buf;
}

std::string clock(double seconds) {
    int64_t total = seconds > 0.0 ? static_cast<int64_t>(seconds + 0.5) : 0;
    if (total >= 3600) {
        int64_t h = total / 3600;
        int64_t m = (total % 3600) / 60;
        int64_t s = total % 60;
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%lld:%02lld:%02lld", static_cast<long long>(h),
                      static_cast<long long>(m), static_cast<long long>(s));
        return buf;
    }
    int64_t m = total / 60;
    int64_t s = total % 60;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02lld:%02lld", static_cast<long long>(m), static_cast<long long>(s));
    return buf;
}

namespace {

std::tm localTm(int64_t timeMs) {
    std::time_t t = static_cast<std::time_t>(timeMs / 1000);
    std::tm out{};
#if defined(_WIN32)
    localtime_s(&out, &t);
#else
    localtime_r(&t, &out);
#endif
    return out;
}

char const* const kMonths[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

} // namespace

std::string date(int64_t timeMs) {
    auto tm = localTm(timeMs);
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%s %d, %d", kMonths[(tm.tm_mon % 12 + 12) % 12], tm.tm_mday, tm.tm_year + 1900);
    return buf;
}

std::string dateTime(int64_t timeMs) {
    auto tm = localTm(timeMs);
    char buf[48];
    std::snprintf(buf, sizeof(buf), "%s %d, %02d:%02d", kMonths[(tm.tm_mon % 12 + 12) % 12], tm.tm_mday, tm.tm_hour,
                  tm.tm_min);
    return buf;
}

std::string shortDate(int64_t timeMs) {
    auto tm = localTm(timeMs);
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%s %d", kMonths[(tm.tm_mon % 12 + 12) % 12], tm.tm_mday);
    return buf;
}

std::string timeOfDay(int64_t timeMs) {
    auto tm = localTm(timeMs);
    char buf[12];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", tm.tm_hour, tm.tm_min);
    return buf;
}

std::string dayKey(int64_t timeMs) {
    auto tm = localTm(timeMs);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    return buf;
}

std::string dayLabel(int64_t timeMs, int64_t nowMs) {
    std::string a = dayKey(timeMs);
    std::string today = dayKey(nowMs);
    if (a == today) return "Today";
    if (a == dayKey(nowMs - 86400000LL)) return "Yesterday";
    return shortDate(timeMs);
}

std::string relative(int64_t timeMs, int64_t nowMs) {
    i64 diff = nowMs - timeMs;
    if (diff < 0) diff = 0;
    i64 sec = diff / 1000;
    if (sec < 45) return "just now";
    if (sec < 3600) return std::to_string(sec / 60) + "m ago";
    if (sec < 86400) return std::to_string(sec / 3600) + "h ago";
    if (sec < 86400LL * 7) return std::to_string(sec / 86400) + "d ago";
    return shortDate(timeMs);
}

char const* difficultyName(int difficulty) {
    switch (difficulty) {
        case 0: return "Easy";
        case 1: return "Normal";
        case 2: return "Hard";
        case 3: return "Harder";
        case 4: return "Insane";
        case 5: return "Demon";
        case 6: return "Auto";
        default: return "Unknown";
    }
}

} // namespace rf::fmt
