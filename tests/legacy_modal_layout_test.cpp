#include <desknx/VisualContracts.hpp>

#include <cassert>

int main() {
    using namespace desknx::ui;

    // Power Menu: shared hit regions cover the visible controls and never
    // overlap the execute action.
    assert(PowerMenuLayout::backButton.height>=44);
    assert(PowerMenuLayout::executeButton.height>=44);
    for(int i=0;i<PowerMenuLayout::RowCount;++i) {
        const auto row=PowerMenuLayout::row(i);
        assert(row.height>=44);
        assert(PowerMenuLayout::rowAt(row.x+1,row.y+1)==i);
    }
    assert(PowerMenuLayout::rowAt(441,300)==-1);
    const auto lastPowerRow=PowerMenuLayout::row(PowerMenuLayout::RowCount-1);
    const auto execute=PowerMenuLayout::executeButton;
    const bool separatedVertically=
        lastPowerRow.y+lastPowerRow.height<=execute.y ||
        execute.y+execute.height<=lastPowerRow.y;
    const bool separatedHorizontally=
        lastPowerRow.x+lastPowerRow.width<=execute.x ||
        execute.x+execute.width<=lastPowerRow.x;
    assert(separatedVertically||separatedHorizontally);

    // Diagnostics header actions are visibly distinct, adequately sized,
    // and contained within the diagnostics surface.
    assert(DiagnosticsLayout::backButton.height>=44);
    assert(DiagnosticsLayout::refreshButton.height>=44);
    assert(DiagnosticsLayout::backButton.inside(DiagnosticsLayout::surface));
    assert(DiagnosticsLayout::refreshButton.inside(DiagnosticsLayout::surface));
    assert(DiagnosticsLayout::backButton.x>=
           DiagnosticsLayout::refreshButton.x+DiagnosticsLayout::refreshButton.width);

    // User Picker uses the same row contract for all visible profiles.
    assert(UserPickerLayout::backButton.height>=44);
    assert(UserPickerLayout::backButton.inside(UserPickerLayout::surface));
    assert(UserPickerLayout::indexAt(371,215,3)==0);
    assert(UserPickerLayout::indexAt(371,UserPickerLayout::FirstRowY+
        2*UserPickerLayout::RowStep+1,3)==2);
    assert(UserPickerLayout::indexAt(371,UserPickerLayout::FirstRowY+
        3*UserPickerLayout::RowStep+1,3)==-1);
    assert(UserPickerLayout::indexAt(369,215,3)==-1);

    // Quick Settings: row lookup rejects gaps/outside points; brightness has
    // a dedicated larger target contained inside the fifth row.
    assert(QuickSettingsLayout::backButton.height>=44);
    for(int i=0;i<QuickSettingsLayout::RowCount;++i) {
        const auto row=QuickSettingsLayout::row(i);
        assert(row.height>=44);
        assert(QuickSettingsLayout::rowAt(row.x+1,row.y+1)==i);
    }
    assert(QuickSettingsLayout::rowAt(325,200)==-1);
    assert(QuickSettingsLayout::rowAt(400,252)==-1);
    assert(QuickSettingsLayout::brightnessTarget.inside(
        QuickSettingsLayout::row(QuickSettingsLayout::RowCount-1)));
    assert(QuickSettingsLayout::brightnessTrack.inside(
        QuickSettingsLayout::row(QuickSettingsLayout::RowCount-1)));
    return 0;
}
