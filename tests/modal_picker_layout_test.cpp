#include "../include/desknx/VisualContracts.hpp"
#include <cassert>

int main() {
    using namespace desknx::ui;

    // Media Picker: all visible rows are 44 px hit targets with a 48 px step.
    assert(MediaPickerLayout::VisibleRows==8);
    assert(MediaPickerLayout::backButton.width>=44&&MediaPickerLayout::backButton.height>=44);
    assert(MediaPickerLayout::albumButton.width>=44&&MediaPickerLayout::albumButton.height>=44);
    assert(MediaPickerLayout::visibleCount(0,20)==8);
    assert(MediaPickerLayout::visibleCount(12,20)==8);
    assert(MediaPickerLayout::offsetForSelection(19,0,20)==12);
    assert(MediaPickerLayout::offsetForSelection(0,12,20)==0);
    for(int row=0;row<8;++row) {
        const auto bounds=MediaPickerLayout::row(row);
        assert(bounds.width==760&&bounds.height==44);
        assert(MediaPickerLayout::visibleRowAt(bounds.x+1,bounds.y+1)==row);
        if(row<7)assert(MediaPickerLayout::visibleRowAt(bounds.x+1,bounds.y+45)==-1);
    }
    assert(MediaPickerLayout::indexAt(300,166,8,20)==8);
    assert(MediaPickerLayout::indexAt(300,166+7*48,8,20)==15);
    assert(MediaPickerLayout::indexAt(300,166+7*48,16,20)==-1);

    // The widened clock/system chip occupies the removed presence area without
    // overlapping the profile target or the right edge of the 1280px canvas.
    assert(LauncherHeaderLayout::clockIndicator.x == 832);
    assert(LauncherHeaderLayout::clockIndicator.width == 370);
    assert(LauncherHeaderLayout::clockIndicator.x +
           LauncherHeaderLayout::clockIndicator.width <= 1280);

    // SteamGridDB match rows use the same positions for paint and tap routing.
    assert(SteamGridDbLayout::MatchVisibleRows==8);
    assert(SteamGridDbLayout::closeButton.width>=44&&SteamGridDbLayout::closeButton.height>=44);
    assert(SteamGridDbLayout::matchSelectButton.height>=44);
    assert(SteamGridDbLayout::matchSearchButton.height>=44);
    for(int row=0;row<8;++row) {
        const auto bounds=SteamGridDbLayout::matchRow(row);
        assert(bounds.height==44);
        assert(SteamGridDbLayout::matchRowAt(bounds.x+1,bounds.y+1)==row);
        if(row<7)assert(SteamGridDbLayout::matchRowAt(bounds.x+1,bounds.y+44)==-1);
    }
    assert(SteamGridDbLayout::matchIndexAt(130,198,3,12)==3);
    assert(SteamGridDbLayout::matchIndexAt(130,198+7*47,3,12)==10);
    assert(SteamGridDbLayout::matchIndexAt(130,198+7*47,8,12)==-1);

    for(int tab=0;tab<4;++tab) {
        const auto bounds=SteamGridDbLayout::artworkTab(tab);
        assert(bounds.width>=44&&bounds.height>=44);
    }
    assert(SteamGridDbLayout::AssetVisibleRows==6);
    for(int row=0;row<6;++row) {
        const auto bounds=SteamGridDbLayout::assetRow(row);
        assert(bounds.width==350&&bounds.height==44);
        assert(SteamGridDbLayout::assetRowAt(bounds.x+1,bounds.y+1)==row);
        if(row<5)assert(SteamGridDbLayout::assetRowAt(bounds.x+1,bounds.y+45)==-1);
    }
    assert(SteamGridDbLayout::assetIndexAt(130,274,2,10)==2);
    assert(SteamGridDbLayout::assetIndexAt(130,274+5*46,2,10)==7);
    for(int i=0;i<4;++i)assert(SteamGridDbLayout::cachedTypeRow(i).height>=44);
    assert(SteamGridDbLayout::restoreButton.height>=44);
    assert(SteamGridDbLayout::titleSearchButton.height>=44);
    assert(SteamGridDbLayout::applyButton.height>=44);
    return 0;
}
