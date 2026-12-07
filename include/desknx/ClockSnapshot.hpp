#pragma once

#include <cstdint>

namespace desknx::widgets::clock {

struct CalendarMetrics {
    bool valid{false};
    int daysInMonth{0};
    int mondayFirstStartColumn{0}; // Monday=0 ... Sunday=6
};

inline bool isLeapYear(int year) noexcept {
    return year > 0 && (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0));
}

inline int daysInMonth(int year, int monthOneBased) noexcept {
    static constexpr int days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (year <= 0 || monthOneBased < 1 || monthOneBased > 12) return 0;
    if (monthOneBased == 2 && isLeapYear(year)) return 29;
    return days[monthOneBased - 1];
}

// tm_wday follows the C convention: Sunday=0 ... Saturday=6.
// Derive the first weekday from today's weekday/day without mktime(), so
// month layout is independent of DST gaps, timezone transitions and locale.
inline CalendarMetrics calculateCalendarMetrics(int year, int monthOneBased,
                                                int dayOfMonth,
                                                int tmWeekday) noexcept {
    CalendarMetrics out{};
    const int monthDays = daysInMonth(year, monthOneBased);
    if (monthDays == 0 || dayOfMonth < 1 || dayOfMonth > monthDays ||
        tmWeekday < 0 || tmWeekday > 6)
        return out;

    const int firstWeekdaySundayFirst =
        (tmWeekday - ((dayOfMonth - 1) % 7) + 7) % 7;
    out.valid = true;
    out.daysInMonth = monthDays;
    out.mondayFirstStartColumn = (firstWeekdaySundayFirst + 6) % 7;
    return out;
}

} // namespace desknx::widgets::clock
