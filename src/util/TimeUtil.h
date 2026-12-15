#ifndef LIBSEAT_TIMEUTIL_H
#define LIBSEAT_TIMEUTIL_H

#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

// ---------------------------------------------------------------------------
// 全系统统一用「秒级时间戳」表示时刻（1970-01-01 起的秒数）。
// 刻意不用 std::chrono / std::optional / std::filesystem，
// 这样 Dev-C++ 5.11（GCC 4.9）和 6.3（GCC 9.2）都能直接编译。
// ---------------------------------------------------------------------------
typedef long long TimePoint;

inline std::tm timeToTm(TimePoint t) {
    std::time_t tt = static_cast<std::time_t>(t);
    std::tm out;
    std::memset(&out, 0, sizeof(out));
    std::tm* p = std::localtime(&tt);
    if (p) out = *p;
    return out;
}

inline TimePoint tmToTime(const std::tm& t) {
    std::tm copy = t;
    copy.tm_isdst = -1;
    return static_cast<TimePoint>(std::mktime(&copy));
}

// 2026-10-05 09:16:00
inline std::string formatTime(TimePoint t) {
    std::tm tm = timeToTm(t);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
                  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                  tm.tm_hour, tm.tm_min, tm.tm_sec);
    return std::string(buf);
}

// 解析 "2026-10-05 09:16:00"，失败返回 false
inline bool parseTime(const std::string& s, TimePoint& out) {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
    if (std::sscanf(s.c_str(), "%d-%d-%d %d:%d:%d",
                    &y, &mo, &d, &h, &mi, &se) != 6) return false;
    if (y < 1900 || mo < 1 || mo > 12 || d < 1 || d > 31) return false;
    if (h < 0 || h > 23 || mi < 0 || mi > 59 || se < 0 || se > 59) return false;

    std::tm tm;
    std::memset(&tm, 0, sizeof(tm));
    tm.tm_year = y - 1900;
    tm.tm_mon  = mo - 1;
    tm.tm_mday = d;
    tm.tm_hour = h;
    tm.tm_min  = mi;
    tm.tm_sec  = se;
    out = tmToTime(tm);
    return true;
}

inline std::string dayKey(TimePoint t) {
    std::tm tm = timeToTm(t);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d",
                  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    return std::string(buf);
}

// 自然月键："2026-10"，R04 的违约计数按它分组
inline std::string monthKey(TimePoint t) {
    std::tm tm = timeToTm(t);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d",
                  tm.tm_year + 1900, tm.tm_mon + 1);
    return std::string(buf);
}

inline TimePoint addMinutes(TimePoint t, int minutes) {
    return t + static_cast<TimePoint>(minutes) * 60;
}

// 左闭右开区间 [aStart, aEnd) 与 [bStart, bEnd) 是否重叠
inline bool overlaps(TimePoint aStart, TimePoint aEnd,
                     TimePoint bStart, TimePoint bEnd) {
    return aStart < bEnd && bStart < aEnd;
}

#endif // LIBSEAT_TIMEUTIL_H
