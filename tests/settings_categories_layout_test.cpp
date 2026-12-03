#include "../include/desknx/VisualContracts.hpp"
#include <array>
#include <cassert>

int main() {
    using namespace desknx::ui;
    using Layout=SettingsCategoryLayout;

    assert(Layout::CategoryCount==4);
    assert(Layout::VisibleRows==8);
    const int expectedCounts[]={11,4,2,3};
    std::array<bool,20> seen{};
    for(int category=0;category<Layout::CategoryCount;++category) {
        assert(Layout::itemCount(category)==expectedCounts[category]);
        const auto tab=Layout::categoryTab(category);
        assert(tab.width>=44&&tab.height>=44);
        assert(Layout::categoryAt(tab.x+tab.width/2,tab.y+tab.height/2)==category);
        if(category>0) {
            const auto previous=Layout::categoryTab(category-1);
            assert(previous.y+previous.height<tab.y);
        }
        for(int local=0;local<Layout::itemCount(category);++local) {
            const int setting=Layout::settingIndex(category,local);
            assert(setting>=0&&setting<19);
            assert(!seen[static_cast<std::size_t>(setting)]);
            seen[static_cast<std::size_t>(setting)]=true;
            assert(Layout::localIndex(category,setting)==local);
            assert(Layout::settingIndex(category,Layout::localIndex(category,setting))==setting);
        }
    }
    for(bool mapped:seen)assert(mapped);

    assert(Layout::settingIndex(0,0)==0&&Layout::settingIndex(0,10)==18);
    assert(Layout::settingIndex(1,0)==6&&Layout::settingIndex(1,2)==8);
    assert(Layout::settingIndex(1,3)==19);
    assert(Layout::localIndex(1,19)==3);
    assert(Layout::settingIndex(2,0)==5&&Layout::settingIndex(2,1)==9);
    assert(Layout::settingIndex(3,0)==11&&Layout::settingIndex(3,2)==10);
    assert(Layout::localIndex(3,13)==1);
    assert(Layout::localIndex(0,13)==-1);
    assert(Layout::localIndex(0,19)==-1);
    assert(Layout::settingIndex(0,11)==-1);

    for(int row=0;row<Layout::VisibleRows;++row) {
        const auto bounds=Layout::row(row);
        const auto decrease=Layout::decrementTarget(row);
        const auto increase=Layout::incrementTarget(row);
        const auto decreasePaint=Layout::decrementButton(row);
        const auto increasePaint=Layout::incrementButton(row);
        assert(bounds.height==44&&bounds.width==616);
        assert(decrease.width==44&&decrease.height==44);
        assert(increase.width==44&&increase.height==44);
        assert(decrease.inside(bounds)&&increase.inside(bounds));
        assert(decreasePaint.inside(decrease)&&increasePaint.inside(increase));
        assert(decrease.x+decrease.width<increase.x);
        assert(Layout::visibleRowAt(bounds.x,bounds.y)==row);
        assert(Layout::visibleRowAt(bounds.x+1,bounds.y+43)==row);
        assert(Layout::visibleRowAt(bounds.x,bounds.y+44)==-1);
        assert(Layout::itemIndexAt(bounds.x+1,bounds.y,0,0)==row);
    }
    assert(Layout::visibleRowAt(Layout::FirstRowX-1,Layout::FirstRowY)==-1);
    assert(Layout::visibleRowAt(Layout::FirstRowX,Layout::FirstRowY+44)==-1);
    assert(Layout::categoryAt(231,180)==-1);
    assert(Layout::categoryAt(300,600)==-1);
    assert(Layout::backButton.width>=44&&Layout::backButton.height>=44);

    assert(Layout::offsetForSelection(0,4,0)==0);
    assert(Layout::offsetForSelection(10,0,0)==3);
    assert(Layout::visibleCount(0,0)==8);
    assert(Layout::visibleCount(0,8)==3);
    assert(Layout::visibleCount(1,0)==4);
    assert(Layout::visibleCount(2,0)==2);
    assert(Layout::visibleCount(3,0)==3);
    assert(Layout::visibleCount(3,3)==0);

    assert(Layout::hasCarousel(3,0));
    assert(Layout::hasCarousel(4,1));
    assert(Layout::hasCarousel(12,0));
    assert(!Layout::hasCarousel(14,0));
    assert(!Layout::hasCarousel(15,1));
    assert(!Layout::hasCarousel(16,0));
    assert(Layout::hasCarousel(16,1));
    assert(Layout::hasCarousel(17,0));
    assert(Layout::hasCarousel(18,1));

    const auto dialog=ResetAppearanceConfirmationLayout::surface;
    const auto confirm=ResetAppearanceConfirmationLayout::confirmButton;
    const auto cancel=ResetAppearanceConfirmationLayout::cancelButton;
    assert(confirm.width>=44&&confirm.height>=44);
    assert(cancel.width>=44&&cancel.height>=44);
    assert(confirm.inside(dialog)&&cancel.inside(dialog));
    assert(confirm.x+confirm.width<cancel.x);
    return 0;
}
