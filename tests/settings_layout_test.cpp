#include "../include/desknx/VisualContracts.hpp"
#include <cassert>

int main() {
    using Settings = desknx::ui::LauncherSettingsLayout;

    assert(Settings::RowCount == 19);
    assert(Settings::VisibleRows == 8);
    assert(Settings::row(0).x == 242 && Settings::row(0).y == 170);
    assert(Settings::row(7).y == 499);
    assert(Settings::row(8).width == 0);

    assert(Settings::visibleRowAt(242, 170) == 0);
    assert(Settings::visibleRowAt(1037, 545) == 7);
    assert(Settings::visibleRowAt(1038, 200) == -1);
    assert(Settings::visibleRowAt(300, 546) == -1);
    assert(Settings::indexAt(242, 170, 0) == 0);
    assert(Settings::indexAt(1037, 545, 11) == 18);
    assert(Settings::indexAt(242, 170, 12) == 12);
    assert(Settings::indexAt(242, 170, 19) == -1);

    for (int row = 0; row < Settings::VisibleRows; ++row) {
        const auto bounds = Settings::row(row);
        const auto previousHit = Settings::decrementTarget(row);
        const auto nextHit = Settings::incrementTarget(row);
        const auto previousPaint = Settings::decrementButton(row);
        const auto nextPaint = Settings::incrementButton(row);

        assert(previousHit.width == 44 && previousHit.height == 44);
        assert(nextHit.width == 44 && nextHit.height == 44);
        assert(!previousHit.inside(bounds)); // Hit targets extend 2 px below the 42 px painted row.
        assert(!nextHit.inside(bounds));
        assert(previousPaint.inside(bounds));
        assert(nextPaint.inside(bounds));
        assert(previousHit.x + previousHit.width <= nextHit.x);
        assert(previousHit.y == nextHit.y);
        assert(previousPaint.x >= previousHit.x);
        assert(previousPaint.y >= previousHit.y);
        assert(previousPaint.x + previousPaint.width <= previousHit.x + previousHit.width);
        assert(previousPaint.y + previousPaint.height <= previousHit.y + previousHit.height);
    }

    assert(Settings::hasCarousel(3, 0));
    assert(Settings::hasCarousel(4, 1));
    assert(Settings::hasCarousel(12, 0));
    assert(!Settings::hasCarousel(14, 0));
    assert(!Settings::hasCarousel(15, 1));
    assert(!Settings::hasCarousel(16, 0));
    assert(Settings::hasCarousel(16, 1));
    assert(Settings::hasCarousel(17, 0));
    assert(Settings::hasCarousel(18, 1));
    assert(!Settings::hasCarousel(19, 1));
    return 0;
}
