#include <desknx/VisualContracts.hpp>

#include <cassert>

int main() {
    using namespace desknx::ui;

    // Header: enlarged targets contain their visible button and the gaps
    // between controls do not trigger adjacent actions.
    for(int i=0;i<LauncherHeaderLayout::ToolCount;++i) {
        const auto visible=LauncherHeaderLayout::toolButton(i);
        const auto target=LauncherHeaderLayout::toolTarget(i);
        assert(visible.height==48);
        assert(target.height>=44);
        assert(visible.inside(target));
        assert(LauncherHeaderLayout::actionAt(
            visible.x+visible.width/2,visible.y+visible.height/2)!=
            LauncherHeaderAction::None);
    }
    assert(LauncherHeaderLayout::actionAt(414,40)==LauncherHeaderAction::Tools);
    assert(LauncherHeaderLayout::actionAt(600,40)==LauncherHeaderAction::UserProfile);
    assert(LauncherHeaderLayout::actionAt(440,40)==LauncherHeaderAction::None);
    assert(LauncherHeaderLayout::actionAt(0,0)==LauncherHeaderAction::None);

    // Empty Desktop: only its two visible actions respond; the gap is inert.
    assert(EmptyDesktopLayout::addAppsButton.height>=44);
    assert(EmptyDesktopLayout::createWorkspaceButton.height>=44);
    assert(EmptyDesktopLayout::actionAt(400,400)==EmptyDesktopAction::AddApps);
    assert(EmptyDesktopLayout::actionAt(700,400)==EmptyDesktopAction::CreateWorkspace);
    assert(EmptyDesktopLayout::actionAt(598,400)==EmptyDesktopAction::None);
    assert(EmptyDesktopLayout::actionAt(600,374)==EmptyDesktopAction::None);

    // Library detail actions are only available when their corresponding
    // selected item and mode make the control visible.
    assert(LibraryDetailLayout::addButton.inside(LibraryDetailLayout::addTarget));
    assert(LibraryDetailLayout::addTarget.height>=44);
    assert(LibraryDetailLayout::artworkPreview.inside(LibraryDetailLayout::panel));
    assert(LibraryDetailLayout::addTarget.inside(LibraryDetailLayout::panel));
    assert(LibraryDetailLayout::favoriteTarget.inside(LibraryDetailLayout::panel));
    assert(LibraryDetailLayout::renameTarget.inside(LibraryDetailLayout::panel));
    assert(LibraryDetailLayout::coverTarget.inside(LibraryDetailLayout::panel));
    assert(LibraryDetailLayout::favoriteButton.inside(LibraryDetailLayout::favoriteTarget));
    assert(LibraryDetailLayout::editModeButton.inside(LibraryDetailLayout::editModeTarget));
    assert(LibraryDetailLayout::renameButton.inside(LibraryDetailLayout::renameTarget));
    assert(LibraryDetailLayout::coverButton.inside(LibraryDetailLayout::coverTarget));
    assert(LibraryDetailLayout::favoriteTarget.x+
           LibraryDetailLayout::favoriteTarget.width<=
           LibraryDetailLayout::renameTarget.x);
    assert(LibraryDetailLayout::renameTarget.x+
           LibraryDetailLayout::renameTarget.width<=
           LibraryDetailLayout::coverTarget.x);
    assert(LibraryDetailLayout::addTarget.y+
           LibraryDetailLayout::addTarget.height<=
           LibraryDetailLayout::favoriteTarget.y);
    assert(LibraryDetailLayout::actionAt(1000,550,false,true,true)==
        LibraryDetailAction::AddToWorkspace);
    assert(LibraryDetailLayout::actionAt(860,590,false,true,true)==
        LibraryDetailAction::ToggleFavorite);
    assert(LibraryDetailLayout::actionAt(1000,590,false,true,true)==
        LibraryDetailAction::ToggleEditMode);
    assert(LibraryDetailLayout::actionAt(940,590,true,true,true)==
        LibraryDetailAction::RenameGame);
    assert(LibraryDetailLayout::actionAt(1080,590,true,true,true)==
        LibraryDetailAction::ChangeCover);
    assert(LibraryDetailLayout::actionAt(960,590,true,true,false)==
        LibraryDetailAction::None);
    assert(LibraryDetailLayout::actionAt(1000,550,false,false,false)==
        LibraryDetailAction::None);

    // Workspace tile drag uses the full dock gesture band but only tab
    // columns can switch workspaces; buttons/gaps do not become tab targets.
    for(int style=0;style<3;++style) {
        const auto firstTab=WorkspaceDockLayout::dragTabTarget(0,style);
        assert(firstTab.height==WorkspaceDockLayout::dragBand.height);
        assert(WorkspaceDockLayout::dragTabSlotAt(
            firstTab.x+firstTab.width/2,firstTab.y+firstTab.height/2,
            style,2,8)==0);
        assert(WorkspaceDockLayout::dragTabSlotAt(
            firstTab.x+firstTab.width+4,firstTab.y+firstTab.height/2,
            style,2,8)==-1);
        assert(WorkspaceDockLayout::dragTabSlotAt(
            firstTab.x+firstTab.width/2,WorkspaceDockLayout::dragBand.y-1,
            style,2,8)==-1);
    }
    return 0;
}
