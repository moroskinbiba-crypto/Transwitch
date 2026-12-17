#include "../include/desknx/VisualContracts.hpp"
#include <cassert>

int main() {
    using namespace desknx::ui;

    // Library toolbar paint bounds and touch actions are identical in both themes.
    for (int theme = 0; theme < 2; ++theme) {
        for (int i = 0; i < LibraryToolbarLayout::ButtonCount; ++i) {
            const auto bounds = LibraryToolbarLayout::button(i, theme);
            assert(bounds.width >= 44 && bounds.height == 44);
            assert(bounds.y == (theme == 1 ? 134 : 122));
            assert(LibraryToolbarLayout::actionAt(
                bounds.x + bounds.width / 2,
                bounds.y + bounds.height / 2, theme) != LibraryToolbarAction::None);
            if (i > 0) {
                const auto previous = LibraryToolbarLayout::button(i - 1, theme);
                assert(previous.x + previous.width < bounds.x);
            }
        }
        assert(LibraryToolbarLayout::actionAt(138, 121, theme) == LibraryToolbarAction::None);
        assert(LibraryToolbarLayout::actionAt(828, 140, theme) == LibraryToolbarAction::None);
    }
    assert(LibraryToolbarLayout::actionAt(138, 122, 0) == LibraryToolbarAction::Search);
    assert(LibraryToolbarLayout::actionAt(756, 134, 1) == LibraryToolbarAction::Add);

    // Library cards use the same positions for painting and hit testing.
    const auto firstCard = LibraryCardGridLayout::card(0, 0);
    const auto lastCard = LibraryCardGridLayout::card(2, 2);
    assert(firstCard.x == 100 && firstCard.y == 200);
    assert(firstCard.width == 230 && firstCard.height == 132);
    assert(lastCard.x == 580 && lastCard.y == 480);
    assert(lastCard.x + lastCard.width == 810);
    assert(lastCard.y + lastCard.height == 612);
    assert(LibraryCardGridLayout::card(0,0).x==100);
    assert(LibraryCardGridLayout::card(0,1).x==340);
    assert(LibraryCardGridLayout::card(0,2).x==580);
    assert(LibraryCardGridLayout::card(1,0).y==340);
    assert(LibraryCardGridLayout::card(2,0).y==480);
    assert(LibraryCardGridLayout::rowAt(200) == 0);
    assert(LibraryCardGridLayout::rowAt(331) == 0);
    assert(LibraryCardGridLayout::rowAt(332) == -1);
    assert(LibraryCardGridLayout::rowAt(340) == 1);
    assert(LibraryCardGridLayout::rowAt(480) == 2);
    assert(LibraryCardGridLayout::rowAt(612) == -1);
    assert(LibraryCardGridLayout::columnAt(100) == 0);
    assert(LibraryCardGridLayout::columnAt(329) == 0);
    assert(LibraryCardGridLayout::columnAt(330) == -1);
    assert(LibraryCardGridLayout::columnAt(340) == 1);
    assert(LibraryCardGridLayout::columnAt(580) == 2);
    const auto favorite = LibraryCardGridLayout::favoriteTarget(1, 1);
    const auto middleCard = LibraryCardGridLayout::card(1, 1);
    assert(favorite.width == 44 && favorite.height == 44);
    assert(favorite.inside(middleCard));

    // Recent/Favorites artwork thumbnails stay inside their 44 px row
    // and leave a stable 14 px gutter before title text.
    for(int row=0;row<ModalListLayout::VisibleRows;++row) {
        const auto bounds=ModalListLayout::row(row);
        const auto thumb=ModalListArtworkLayout::thumbnail(row);
        const auto title=ModalListArtworkLayout::title(row);
        assert(thumb.width==36&&thumb.height==36&&thumb.inside(bounds));
        assert(title.x-thumb.x-thumb.width==14);
        assert(title.y==bounds.y+4&&title.height==36);
        assert(thumb.y==bounds.y+4);
    }

    // Widget Editor: visible controls stay compact; touch targets are 44x44.
    const auto closePaint = WidgetEditorLayout::closeButton();
    const auto closeHit = WidgetEditorLayout::closeTarget();
    assert(closeHit.width >= 44 && closeHit.height == 44);
    assert(closePaint.x == closeHit.x && closePaint.width == closeHit.width);
    for (int row = 0; row < 7; ++row) {
        const auto bounds = WidgetEditorLayout::row(row);
        const auto decPaint = WidgetEditorLayout::decrementButton(row);
        const auto incPaint = WidgetEditorLayout::incrementButton(row);
        const auto decHit = WidgetEditorLayout::decrementTarget(row);
        const auto incHit = WidgetEditorLayout::incrementTarget(row);
        assert(bounds.height == 44);
        assert(decHit.width == 44 && decHit.height == 44);
        assert(incHit.width == 44 && incHit.height == 44);
        assert(decHit.inside(bounds) && incHit.inside(bounds));
        assert(decPaint.inside(decHit) && incPaint.inside(incHit));
        assert(decHit.x + decHit.width == incHit.x);
        assert(WidgetEditorLayout::rowAt(bounds.y, 7) == row);
        assert(WidgetEditorLayout::rowAt(bounds.y + 43, 7) == row);
        assert(WidgetEditorLayout::rowAt(bounds.y + 44, 7) == -1);
    }
    assert(WidgetEditorLayout::rowAt(187, 7) == -1);
    assert(WidgetEditorLayout::rowAt(552, 7) == -1);
    assert(WidgetEditorLayout::rowAt(188, 0) == -1);
    return 0;
}
