#include "../include/desknx/VisualContracts.hpp"
#include <cassert>

int main() {
    using namespace desknx::ui;
    assert(ToolsMenuLayout::CardCount==8);
    for(int index=0;index<ToolsMenuLayout::CardCount;++index) {
        const auto bounds=ToolsMenuLayout::card(index);
        assert(bounds.width>=44&&bounds.height>=44);
        assert(ToolsMenuLayout::actionAt(bounds.x+bounds.width/2,bounds.y+bounds.height/2)==
            ToolsMenuLayout::actionForIndex(index));
        assert(ToolsMenuLayout::indexForAction(ToolsMenuLayout::actionForIndex(index))==index);
        if(index%4>0) {
            const auto previous=ToolsMenuLayout::card(index-1);
            assert(previous.x+previous.width<bounds.x);
        }
        if(index>=4) {
            const auto above=ToolsMenuLayout::card(index-4);
            assert(above.y+above.height<bounds.y);
        }
    }
    assert(ToolsMenuLayout::backButton.width>=44&&ToolsMenuLayout::backButton.height==44);
    assert(ToolsMenuLayout::actionAt(ToolsMenuLayout::backButton.x+2,
        ToolsMenuLayout::backButton.y+2)==ToolMenuAction::Back);
    assert(ToolsMenuLayout::actionAt(388,360)==ToolMenuAction::None);
    assert(ToolsMenuLayout::actionForIndex(-1)==ToolMenuAction::None);
    assert(ToolsMenuLayout::indexForAction(ToolMenuAction::None)==-1);

    assert(ModalListLayout::VisibleRows==9);
    assert(ModalListLayout::RowHeight==44&&ModalListLayout::RowStep==44);
    for(int row=0;row<ModalListLayout::VisibleRows;++row) {
        const auto bounds=ModalListLayout::row(row);
        assert(bounds.width==724&&bounds.height==44);
        assert(ModalListLayout::visibleRowAt(bounds.x,bounds.y)==row);
        assert(ModalListLayout::visibleRowAt(bounds.x+bounds.width-1,
            bounds.y+bounds.height-1)==row);
        assert(ModalListLayout::visibleRowAt(bounds.x,bounds.y+bounds.height)==
            (row==ModalListLayout::VisibleRows-1?-1:row+1));
        const auto remove=ModalListLayout::favoriteRemoveTarget(row);
        assert(remove.width==44&&remove.height==44&&remove.inside(bounds));
    }
    assert(ModalListLayout::visibleRowAt(277,ModalListLayout::FirstRowY)==-1);
    assert(ModalListLayout::visibleRowAt(278,177)==-1);
    assert(ModalListLayout::visibleRowAt(1002,ModalListLayout::FirstRowY)==-1);
    assert(ModalListLayout::itemIndexAt(290,178,9,20)==9);
    assert(ModalListLayout::itemIndexAt(290,178+8*44,9,18)==17);
    assert(ModalListLayout::itemIndexAt(290,178+8*44,9,17)==-1);
    assert(ModalListLayout::visibleCount(20,0)==9);
    assert(ModalListLayout::visibleCount(20,11)==9);
    assert(ModalListLayout::visibleCount(20,18)==2);
    assert(ModalListLayout::visibleCount(0,0)==0);
    assert(ModalListLayout::offsetForSelection(0,5,20)==0);
    assert(ModalListLayout::offsetForSelection(12,0,20)==4);
    assert(ModalListLayout::offsetForSelection(19,11,20)==11);
    assert(ModalListLayout::offsetForSelection(4,4,5)==0);
    assert(ModalListLayout::backButton.height==44&&ModalListLayout::primaryButton.height==44);
    assert(!ModalListLayout::list.contains(278,ModalListLayout::FirstRowY-1));
    return 0;
}
