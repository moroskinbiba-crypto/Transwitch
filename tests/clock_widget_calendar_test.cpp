#include <desknx/ClockSnapshot.hpp>
#include <cassert>
#include <cstdio>

int main() {
    using namespace desknx::widgets::clock;

    assert(isLeapYear(2000));
    assert(!isLeapYear(1900));
    assert(isLeapYear(2024));
    assert(!isLeapYear(2100));
    assert(!isLeapYear(0));

    assert(daysInMonth(2024, 2) == 29);
    assert(daysInMonth(2025, 2) == 28);
    assert(daysInMonth(2024, 4) == 30);
    assert(daysInMonth(2024, 12) == 31);
    assert(daysInMonth(2024, 0) == 0);
    assert(daysInMonth(2024, 13) == 0);

    // 1 August 2021 was Sunday -> Monday-first column 6.
    auto august = calculateCalendarMetrics(2021, 8, 1, 0);
    assert(august.valid && august.daysInMonth == 31);
    assert(august.mondayFirstStartColumn == 6);

    // 29 February 2024 was Thursday -> Monday-first column 3.
    auto leap = calculateCalendarMetrics(2024, 2, 29, 4);
    assert(leap.valid && leap.daysInMonth == 29);
    assert(leap.mondayFirstStartColumn == 3);

    // 1 January 2024 was Monday -> column 0.
    auto january = calculateCalendarMetrics(2024, 1, 1, 1);
    assert(january.valid && january.mondayFirstStartColumn == 0);

    assert(!calculateCalendarMetrics(2024, 2, 30, 4).valid);
    assert(!calculateCalendarMetrics(2024, 2, 29, 7).valid);
    assert(!calculateCalendarMetrics(0, 1, 1, 1).valid);

    std::puts("clock_widget_calendar_test: ok");
    return 0;
}
