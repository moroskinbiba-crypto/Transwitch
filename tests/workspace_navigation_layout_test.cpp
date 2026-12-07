#include "../include/desknx/VisualContracts.hpp"
#include <cassert>
int main() {
    using namespace desknx::ui;
    assert(WorkspaceMenuLayout::ActionCount==6);
    for(int i=0;i<WorkspaceMenuLayout::ActionCount;++i) {
        const auto r=WorkspaceMenuLayout::row(i);
        assert(r.width==500&&r.height==44);
        assert(WorkspaceMenuLayout::actionAt(r.x+1,r.y+1)==static_cast<WorkspaceMenuAction>(i+1));
        if(i>0)assert(r.y-WorkspaceMenuLayout::row(i-1).y==46);
    }
    assert(WorkspaceMenuLayout::actionAt(0,238)==WorkspaceMenuAction::None);
    assert(WorkspaceMenuLayout::indexOf(WorkspaceMenuAction::MoveSelectedTile)==1);
    assert(WorkspaceMenuLayout::indexOf(WorkspaceMenuAction::Cancel)==5);
    assert(WorkspaceMenuLayout::indexOf(WorkspaceMenuAction::None)==-1);
    assert(WorkspacePickerLayout::VisibleRows==8);
    assert(WorkspacePickerLayout::visibleCount(0,12)==8);
    assert(WorkspacePickerLayout::visibleCount(8,12)==4);
    assert(WorkspacePickerLayout::offsetForSelection(11,0,12)==4);
    assert(WorkspacePickerLayout::offsetForSelection(0,4,12)==0);
    for(int i=0;i<8;++i) {
        const auto r=WorkspacePickerLayout::row(i);
        assert(r.width==560&&r.height==44);
        assert(WorkspacePickerLayout::visibleRowAt(r.x+1,r.y+1)==i);
        if(i<7)assert(WorkspacePickerLayout::visibleRowAt(r.x+1,r.y+45)==-1);
    }
    assert(WorkspacePickerLayout::indexAt(400,168,4,12)==4);
    assert(WorkspacePickerLayout::indexAt(400,168+7*48,4,12)==11);
    assert(WorkspacePickerLayout::indexAt(400,168+7*48,8,12)==-1);
    assert(WorkspacePickerLayout::cancelButton.width>=44&&WorkspacePickerLayout::cancelButton.height>=44);
    assert(WorkspaceAppearanceLayout::RowCount==7);
    assert(WorkspaceAppearanceLayout::rowAt(341,217)==0);
    assert(WorkspaceAppearanceLayout::rowAt(341,260)==-1);
    assert(WorkspaceAppearanceLayout::rowAt(341,505)==6);
    assert(WorkspaceAppearanceLayout::rowAt(341,549)==-1);
    assert(WorkspaceAppearanceLayout::closeButton.width>=44&&WorkspaceAppearanceLayout::closeButton.height>=44);
    for(int i=1;i<=4;++i) {
        const auto r=WorkspaceAppearanceLayout::row(i);
        const auto d=WorkspaceAppearanceLayout::decrementTarget(i);
        const auto u=WorkspaceAppearanceLayout::incrementTarget(i);
        assert(d.width==44&&d.height==44&&d.inside(r));
        assert(u.width==44&&u.height==44&&u.inside(r));
        assert(d.x+d.width<=u.x);
        assert(WorkspaceAppearanceLayout::decrementButton(i).inside(d));
        assert(WorkspaceAppearanceLayout::incrementButton(i).inside(u));
    }
    assert(WorkspaceAppearanceLayout::decrementTarget(0).width==0);
    assert(WorkspaceAppearanceLayout::incrementTarget(5).width==0);
    assert(WorkspaceDeleteConfirmationInitialFocus==1);
    assert(WorkspaceAppearanceResetConfirmationLayout::initialFocus==1);
    assert(WorkspaceAppearanceResetConfirmationLayout::resetButton.width>=44);
    assert(WorkspaceAppearanceResetConfirmationLayout::cancelButton.height>=44);
    return 0;
}
