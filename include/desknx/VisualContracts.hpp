#pragma once
#include "TypographyTokens.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace desknx::ui {

inline std::size_t Utf8CodepointLength(const std::string& value,std::size_t offset) noexcept {
    if(offset>=value.size())return 0;
    const auto lead=static_cast<unsigned char>(value[offset]);
    if(lead<0x80)return 1;
    std::size_t length=0;
    if(lead>=0xC2&&lead<=0xDF)length=2;
    else if(lead>=0xE0&&lead<=0xEF)length=3;
    else if(lead>=0xF0&&lead<=0xF4)length=4;
    else return 1;
    if(offset+length>value.size())return 1;
    for(std::size_t i=1;i<length;++i)
        if((static_cast<unsigned char>(value[offset+i])&0xC0)!=0x80)return 1;
    const auto second=static_cast<unsigned char>(value[offset+1]);
    if((lead==0xE0&&second<0xA0)||(lead==0xED&&second>=0xA0)||
       (lead==0xF0&&second<0x90)||(lead==0xF4&&second>=0x90))return 1;
    return length;
}
inline std::size_t PreviousUtf8CodepointStart(const std::string& value,std::size_t end) noexcept {
    if(end==0)return 0;
    std::size_t position=end-1;
    while(position>0&&(static_cast<unsigned char>(value[position])&0xC0)==0x80)--position;
    return position;
}
inline bool IsInlineTextWhitespace(char value) noexcept {
    return value==' '||value=='\t'||value=='\f'||value=='\v';
}
template<typename Measure>
std::vector<std::string> WrapUtf8Text(const std::string& value,int maxWidth,int maxLines,
                                      Measure measure,
                                      const std::string& ellipsis="\xE2\x80\xA6") {
    std::vector<std::string> lines;
    if(value.empty()||maxWidth<=0||maxLines<=0)return lines;
    std::string currentLine;
    std::size_t position=0;
    bool truncated=false;
    const auto pushLine=[&]() {
        lines.push_back(std::move(currentLine));
        currentLine.clear();
    };
    while(position<value.size()) {
        if(value[position]=='\n'||value[position]=='\r') {
            if(value[position]=='\r'&&position+1<value.size()&&value[position+1]=='\n')position+=2;
            else ++position;
            pushLine();
            if(static_cast<int>(lines.size())>=maxLines&&position<value.size()) {
                truncated=true;
                break;
            }
            continue;
        }
        while(position<value.size()&&IsInlineTextWhitespace(value[position]))++position;
        if(position>=value.size())break;
        if(value[position]=='\n'||value[position]=='\r')continue;
        const std::size_t wordStart=position;
        while(position<value.size()&&value[position]!='\n'&&value[position]!='\r'&&
              !IsInlineTextWhitespace(value[position]))
            position+=Utf8CodepointLength(value,position);
        const std::string word=value.substr(wordStart,position-wordStart);
        const std::string candidate=currentLine.empty()?word:currentLine+" "+word;
        if(measure(candidate)<=maxWidth) {
            currentLine=candidate;
            continue;
        }
        if(!currentLine.empty()) {
            pushLine();
            if(static_cast<int>(lines.size())>=maxLines) {
                truncated=true;
                break;
            }
        }
        if(measure(word)<=maxWidth) {
            currentLine=word;
            continue;
        }
        std::string chunk;
        std::size_t wordPosition=0;
        while(wordPosition<word.size()) {
            const std::size_t length=Utf8CodepointLength(word,wordPosition);
            const std::string cp=word.substr(wordPosition,length);
            if(chunk.empty()||measure(chunk+cp)<=maxWidth)chunk+=cp;
            else {
                lines.push_back(std::move(chunk));
                chunk.clear();
                if(static_cast<int>(lines.size())>=maxLines) {
                    truncated=true;
                    break;
                }
                chunk=cp;
            }
            wordPosition+=length;
        }
        if(truncated)break;
        currentLine=std::move(chunk);
    }
    if(!truncated&&(!currentLine.empty()||lines.empty()))pushLine();
    if(truncated&&!lines.empty()) {
        std::string& last=lines.back();
        if(measure(ellipsis)<=maxWidth) {
            while(!last.empty()&&measure(last+ellipsis)>maxWidth)
                last.resize(PreviousUtf8CodepointStart(last,last.size()));
            if(measure(last+ellipsis)<=maxWidth)last+=ellipsis;
            else last=ellipsis;
        } else last.clear();
    }
    return lines;
}

struct ChromeRect {
    int x{0},y{0},width{0},height{0};
    constexpr bool contains(int px,int py) const noexcept {
        return width>0&&height>0&&px>=x&&px<x+width&&py>=y&&py<y+height;
    }
    constexpr bool inside(const ChromeRect& outer) const noexcept {
        return x>=outer.x&&y>=outer.y&&x+width<=outer.x+outer.width&&
            y+height<=outer.y+outer.height;
    }
};

// Shared home-screen grid geometry. The same contract drives rendering and
// pointer-to-cell mapping; changing it cannot silently desynchronise hitboxes.
// Larger cover-first tiles are adapted to the existing footer and dock bands.
struct HomeWorkspaceGridLayout {
    static constexpr int Columns=6;
    static constexpr int Rows=3;
    static constexpr int Left=65;
    static constexpr int Top=134;
    static constexpr int CellWidth=180;
    static constexpr int CellHeight=128;
    static constexpr int GapX=14;
    static constexpr int GapY=12;
    static constexpr int PitchX=CellWidth+GapX;
    static constexpr int PitchY=CellHeight+GapY;

    static constexpr int Right() noexcept {
        return Left+Columns*CellWidth+(Columns-1)*GapX;
    }
    static constexpr int Bottom() noexcept {
        return Top+Rows*CellHeight+(Rows-1)*GapY;
    }
    static constexpr ChromeRect cell(int column,int row) noexcept {
        if(column<0||column>=Columns||row<0||row>=Rows)return {};
        return {Left+column*PitchX,Top+row*PitchY,CellWidth,CellHeight};
    }
    static constexpr ChromeRect tile(int column,int row,int spanWidth=1,
                                     int spanHeight=1) noexcept {
        if(column<0||row<0||spanWidth<=0||spanHeight<=0||
           column+spanWidth>Columns||row+spanHeight>Rows)return {};
        return {Left+column*PitchX,Top+row*PitchY,
                spanWidth*CellWidth+(spanWidth-1)*GapX,
                spanHeight*CellHeight+(spanHeight-1)*GapY};
    }
};

// Display-only corner markers for artwork tiles. Coordinates are relative to
// the clipped artwork viewport and intentionally never become input targets.
struct HomeTileBadgeLayout {
    static constexpr ChromeRect homebrewBadge{8,8,90,22};
    static constexpr ChromeRect favoriteBadge(int viewportWidth) noexcept {
        if(viewportWidth<homebrewBadge.x+homebrewBadge.width+36)return {};
        return {viewportWidth-36,8,28,28};
    }
    static constexpr ChromeRect favoriteBadgeLeading() noexcept {
        return {8,8,28,28};
    }
    static constexpr bool homebrewAndFavoriteFit(int viewportWidth) noexcept {
        const auto favorite=favoriteBadge(viewportWidth);
        return favorite.width>0&&
            homebrewBadge.x+homebrewBadge.width<=favorite.x;
    }
};

// Deterministic diagonal LiveArea-inspired ribbons for SOCOMA cover fallbacks.
// The geometry is relative to the artwork viewport, stays inset from rounded
// corners, and is shared by the SDL painter and host geometry tests.
struct HomeArtworkRibbon {
    int x1{0},y1{0},x2{0},y2{0};
    int thickness{0};
    int alpha{0};
    constexpr bool valid() const noexcept {
        return x2>x1&&thickness>0&&alpha>0;
    }
};
struct HomeArtworkFallbackLayout {
    static constexpr int RibbonCount=4;
    static constexpr ChromeRect innerBounds(int width,int height,int radius) noexcept {
        const int inset=std::max(11,std::max(0,radius)*45/100)+1;
        return {inset,inset,std::max(0,width-inset*2),
                std::max(0,height-inset*2)};
    }
    static constexpr HomeArtworkRibbon ribbon(int width,int height,int radius,
                                               int index) noexcept {
        if(index<0||index>=RibbonCount)return {};
        const auto inner=innerBounds(width,height,radius);
        const int dx=inner.width;
        const int dy=dx*58/100;
        const int span=inner.height;
        if(dx<=16||span<=16||dy<=0)return {};
        constexpr int fractions[RibbonCount]={18,42,64,84};
        constexpr int widths[RibbonCount]={62,16,72,12};
        constexpr int alphas[RibbonCount]={20,34,16,28};
        const int yStart=inner.y+span*fractions[index]/100-dy/2;
        const int maxY=inner.y+span;
        const int t0=yStart<inner.y
            ?std::min(1000,((inner.y-yStart)*1000+dy-1)/dy):0;
        const int t1=yStart+dy>maxY
            ?std::max(0,std::min(1000,(maxY-yStart)*1000/dy)):1000;
        if(t1<=t0)return {};
        return {
            inner.x+dx*t0/1000,
            yStart+dy*t0/1000,
            inner.x+dx*t1/1000,
            yStart+dy*t1/1000,
            std::max(2,std::max(0,radius)*widths[index]/100),
            alphas[index]
        };
    }
};
enum class WorkspaceFooterAction { None,DecreaseTileSize,IncreaseTileSize,RemoveTile };
struct WorkspaceFooterLayout {
    // The footer is deliberately separated from the workspace dock by 10 px.
    // Every visible footer action now has a >=44 px touch target.
    static constexpr ChromeRect surface{28,548,1224,66};
    static constexpr ChromeRect statusIndicator{48,578,7,7};
    static constexpr ChromeRect statusLabel{68,568,552,18};
    static constexpr ChromeRect globalHintLabel{68,590,552,14};
    static constexpr ChromeRect widgetSettingsButton{642,559,190,44};
    static constexpr ChromeRect tileSizeDecreaseButton{650,559,165,44};
    static constexpr ChromeRect tileSizeIncreaseButton{826,559,165,44};
    static constexpr ChromeRect removeTileButton{1002,559,228,44};
    static constexpr ChromeRect hintButton(int index) noexcept {
        const int slot=index<0?0:(index>3?3:index);
        return {642+slot*148,559,140,44};
    }
    static constexpr ChromeRect widgetActionButton(int index) noexcept {
        const int slot=index<0?0:(index>2?2:index);
        return {842+slot*128,559,120,44};
    }
    static constexpr WorkspaceFooterAction actionAt(int x,int y) noexcept {
        if(tileSizeDecreaseButton.contains(x,y))return WorkspaceFooterAction::DecreaseTileSize;
        if(tileSizeIncreaseButton.contains(x,y))return WorkspaceFooterAction::IncreaseTileSize;
        if(removeTileButton.contains(x,y))return WorkspaceFooterAction::RemoveTile;
        return WorkspaceFooterAction::None;
    }
};

// Shared geometry for the scrollable launcher-settings list. The visual
// arrows are smaller than their 44x44 hit targets, and all hit targets fit
// inside the existing row column without overlapping one another.
struct LauncherSettingsLayout {
    static constexpr int RowCount = 19;
    static constexpr int VisibleRows = 8;
    static constexpr int FirstRowY = 170;
    static constexpr int RowStep = 47;
    static constexpr int RowHeight = 42;
    static constexpr int FirstRowX = 242;
    static constexpr int RowWidth = 796;
    static constexpr int ValueTextRight = 936;

    static constexpr ChromeRect row(int visibleRow) noexcept {
        if (visibleRow < 0 || visibleRow >= VisibleRows) return {};
        return {FirstRowX, FirstRowY + visibleRow * RowStep, RowWidth, RowHeight};
    }
    static constexpr ChromeRect decrementTarget(int visibleRow) noexcept {
        if (visibleRow < 0 || visibleRow >= VisibleRows) return {};
        return {942, FirstRowY + visibleRow * RowStep, 44, 44};
    }
    static constexpr ChromeRect incrementTarget(int visibleRow) noexcept {
        if (visibleRow < 0 || visibleRow >= VisibleRows) return {};
        return {990, FirstRowY + visibleRow * RowStep, 44, 44};
    }
    static constexpr ChromeRect decrementButton(int visibleRow) noexcept {
        if (visibleRow < 0 || visibleRow >= VisibleRows) return {};
        return {946, FirstRowY + visibleRow * RowStep + 3, 36, 36};
    }
    static constexpr ChromeRect incrementButton(int visibleRow) noexcept {
        if (visibleRow < 0 || visibleRow >= VisibleRows) return {};
        return {994, FirstRowY + visibleRow * RowStep + 3, 36, 36};
    }
    static constexpr int visibleRowAt(int x, int y) noexcept {
        if (x < FirstRowX || x >= FirstRowX + RowWidth ||
            y < FirstRowY || y >= FirstRowY + VisibleRows * RowStep) return -1;
        const int rowIndex = (y - FirstRowY) / RowStep;
        return rowIndex >= 0 && rowIndex < VisibleRows ? rowIndex : -1;
    }
    static constexpr int indexAt(int x, int y, int offset) noexcept {
        const int visible = visibleRowAt(x, y);
        if (visible < 0 || offset < 0) return -1;
        const int index = offset + visible;
        return index < RowCount ? index : -1;
    }
    static constexpr bool hasCarousel(int index, int themeIndex) noexcept {
        return index == 3 || index == 4 || index == 12 ||
               index == 17 || index == 18 || (index == 16 && themeIndex == 1);
    }
};


enum class SettingsCategory : std::uint8_t {
    Appearance, Workspace, LibraryArtwork, System
};

struct SettingsCategoryLayout {
    static constexpr int CategoryCount=4;
    static constexpr int VisibleRows=8;
    static constexpr int FirstRowX=424;
    static constexpr int FirstRowY=176;
    static constexpr int RowStep=48;
    static constexpr int RowHeight=44;
    static constexpr int RowWidth=616;
    static constexpr int ValueTextRight=920;
    static constexpr ChromeRect backButton{936,60,104,48};

    static constexpr ChromeRect categoryTab(int category) noexcept {
        if(category<0||category>=CategoryCount)return {};
        return {232,176+category*88,168,72};
    }
    static constexpr int categoryAt(int x,int y) noexcept {
        for(int category=0;category<CategoryCount;++category)
            if(categoryTab(category).contains(x,y))return category;
        return -1;
    }
    static constexpr ChromeRect row(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=VisibleRows)return {};
        return {FirstRowX,FirstRowY+visibleRow*RowStep,RowWidth,RowHeight};
    }
    static constexpr ChromeRect decrementTarget(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=VisibleRows)return {};
        return {930,FirstRowY+visibleRow*RowStep,44,44};
    }
    static constexpr ChromeRect incrementTarget(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=VisibleRows)return {};
        return {978,FirstRowY+visibleRow*RowStep,44,44};
    }
    static constexpr ChromeRect decrementButton(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=VisibleRows)return {};
        return {934,FirstRowY+visibleRow*RowStep+4,36,36};
    }
    static constexpr ChromeRect incrementButton(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=VisibleRows)return {};
        return {982,FirstRowY+visibleRow*RowStep+4,36,36};
    }
    static constexpr int visibleRowAt(int x,int y) noexcept {
        if(x<FirstRowX||x>=FirstRowX+RowWidth||
           y<FirstRowY||y>=FirstRowY+VisibleRows*RowStep)return -1;
        const int rowIndex=(y-FirstRowY)/RowStep;
        return rowIndex>=0&&rowIndex<VisibleRows&&
            y<FirstRowY+rowIndex*RowStep+RowHeight?rowIndex:-1;
    }
    static constexpr int itemCount(int category) noexcept {
        switch(static_cast<SettingsCategory>(category)) {
            case SettingsCategory::Appearance:return 11;
            case SettingsCategory::Workspace:return 4;
            case SettingsCategory::LibraryArtwork:return 2;
            case SettingsCategory::System:return 3;
        }
        return 0;
    }
    static constexpr int settingIndex(int category,int localIndex) noexcept {
        if(localIndex<0||localIndex>=itemCount(category))return -1;
        switch(static_cast<SettingsCategory>(category)) {
            case SettingsCategory::Appearance:
                switch(localIndex) {
                    case 0:return 0; case 1:return 1; case 2:return 2;
                    case 3:return 3; case 4:return 4; case 5:return 12;
                    case 6:return 14; case 7:return 15; case 8:return 16;
                    case 9:return 17; case 10:return 18;
                    default:return -1;
                }
            case SettingsCategory::Workspace:
                switch(localIndex) {
                    case 0:return 19; // Lead with context and a direct route to active workspace settings.
                    case 1:return 6; case 2:return 7; case 3:return 8;
                    default:return -1;
                }
            case SettingsCategory::LibraryArtwork:
                switch(localIndex) {
                    case 0:return 5; case 1:return 9;
                    default:return -1;
                }
            case SettingsCategory::System:
                switch(localIndex) {
                    case 0:return 11; case 1:return 13; case 2:return 10;
                    default:return -1;
                }
        }
        return -1;
    }
    static constexpr int localIndex(int category,int setting) noexcept {
        for(int local=0;local<itemCount(category);++local)
            if(settingIndex(category,local)==setting)return local;
        return -1;
    }
    static constexpr int itemIndexAt(int x,int y,int category,int offset) noexcept {
        const int rowIndex=visibleRowAt(x,y);
        if(rowIndex<0||offset<0)return -1;
        const int local=offset+rowIndex;
        return local<itemCount(category)?local:-1;
    }
    static constexpr int visibleCount(int category,int offset) noexcept {
        const int count=itemCount(category);
        if(count<=0||offset<0||offset>=count)return 0;
        const int remaining=count-offset;
        return remaining<VisibleRows?remaining:VisibleRows;
    }
    static constexpr int offsetForSelection(int selected,int offset,int category) noexcept {
        const int count=itemCount(category);
        if(count<=VisibleRows||count<=0)return 0;
        const int maximumOffset=count-VisibleRows;
        int result=offset<0?0:(offset>maximumOffset?maximumOffset:offset);
        if(selected<result)result=selected;
        else if(selected>=result+VisibleRows)result=selected-VisibleRows+1;
        return result<0?0:(result>maximumOffset?maximumOffset:result);
    }
    static constexpr bool hasCarousel(int setting,int themeIndex) noexcept {
        return setting==3||setting==4||setting==12||setting==17||setting==18||
               (setting==16&&themeIndex==1);
    }
};

struct ResetAppearanceConfirmationLayout {
    static constexpr ChromeRect surface{318,205,644,310};
    static constexpr ChromeRect confirmButton{354,426,258,48};
    static constexpr ChromeRect cancelButton{632,426,294,48};
};

enum class LibraryToolbarAction : std::uint8_t {
    None, Search, Sort, Filter, ClearSearch, Rescan, Close, Add
};

// Geometry shared by the library toolbar renderer and touch dispatcher.
// The visual chips are now full-height 44 px controls: no invisible hitbox
// overlaps the title above or the status line below.
struct LibraryToolbarLayout {
    static constexpr int ButtonHeight = 44;
    static constexpr int ButtonCount = 7;

    static constexpr ChromeRect button(int index,int themeIndex) noexcept {
        const int y = themeIndex == 1 ? 134 : 122;
        switch(index) {
            case 0: return {138,y,96,ButtonHeight};
            case 1: return {242,y,82,ButtonHeight};
            case 2: return {332,y,112,ButtonHeight};
            case 3: return {452,y,82,ButtonHeight};
            case 4: return {542,y,126,ButtonHeight};
            case 5: return {676,y,72,ButtonHeight};
            case 6: return {756,y,72,ButtonHeight};
            default: return {};
        }
    }

    static constexpr LibraryToolbarAction actionAt(int x,int y,int themeIndex) noexcept {
        for(int i=0;i<ButtonCount;++i) {
            if(!button(i,themeIndex).contains(x,y))continue;
            switch(i) {
                case 0:return LibraryToolbarAction::Search;
                case 1:return LibraryToolbarAction::Sort;
                case 2:return LibraryToolbarAction::Filter;
                case 3:return LibraryToolbarAction::ClearSearch;
                case 4:return LibraryToolbarAction::Rescan;
                case 5:return LibraryToolbarAction::Close;
                case 6:return LibraryToolbarAction::Add;
                default:break;
            }
        }
        return LibraryToolbarAction::None;
    }
};

enum class LibraryDetailAction : std::uint8_t {
    None, AddToWorkspace, ToggleFavorite, ToggleEditMode, RenameGame, ChangeCover
};

// The selected-item panel has a primary Add action and a secondary game-only
// action row. Visual button bounds stay compact; enlarged hit bounds are
// disjoint and never make invisible controls actionable.
struct LibraryDetailLayout {
    // All coordinates are on the 1280x720 logical canvas. The panel and
    // selected artwork preview are shared by both theme painters.
    static constexpr ChromeRect panel{825,180,375,438};
    static constexpr ChromeRect artworkPreview{845,190,335,108};
    static constexpr ChromeRect addButton{847,532,330,38};
    static constexpr ChromeRect addTarget{843,528,338,44};
    static constexpr ChromeRect favoriteButton{847,578,40,32};
    static constexpr ChromeRect favoriteTarget{843,572,48,44};
    static constexpr ChromeRect editModeButton{899,578,278,32};
    static constexpr ChromeRect editModeTarget{895,572,286,44};
    static constexpr ChromeRect renameButton{895,578,114,32};
    static constexpr ChromeRect renameTarget{891,572,122,44};
    static constexpr ChromeRect coverButton{1017,578,160,32};
    static constexpr ChromeRect coverTarget{1013,572,168,44};

    static constexpr LibraryDetailAction actionAt(int x,int y,bool editing,
            bool hasSelection,bool selectedGame) noexcept {
        if(!hasSelection)return LibraryDetailAction::None;
        if(addTarget.contains(x,y))return LibraryDetailAction::AddToWorkspace;
        if(!selectedGame)return LibraryDetailAction::None;
        if(favoriteTarget.contains(x,y))return LibraryDetailAction::ToggleFavorite;
        if(editing) {
            if(renameTarget.contains(x,y))return LibraryDetailAction::RenameGame;
            if(coverTarget.contains(x,y))return LibraryDetailAction::ChangeCover;
        } else if(editModeTarget.contains(x,y)) {
            return LibraryDetailAction::ToggleEditMode;
        }
        return LibraryDetailAction::None;
    }
};

// The 3x3 artwork grid has a 10 px visual gap between cards. These bounds
// are used by both painting and touch lookup so the visible card and the
// selected application cannot drift apart after layout changes.
struct LibraryCardGridLayout {
    // The 3x3 cover grid occupies a 730x420 left pane beside a readable
    // 375 px details pane. These bounds are shared by paint and touch.
    static constexpr int FirstX = 100;
    static constexpr int FirstY = 200;
    static constexpr int CardWidth = 230;
    static constexpr int CardHeight = 132;
    static constexpr int ColumnStep = 240;
    static constexpr int RowStep = 140;
    static constexpr int Rows = 3;
    static constexpr int Columns = 3;

    static constexpr ChromeRect card(int row,int column) noexcept {
        if(row<0||row>=Rows||column<0||column>=Columns)return {};
        return {FirstX+column*ColumnStep,FirstY+row*RowStep,
                CardWidth,CardHeight};
    }
    static constexpr int rowAt(int y) noexcept {
        for(int row=0;row<Rows;++row) {
            const int top=FirstY+row*RowStep;
            if(y>=top&&y<top+CardHeight)return row;
        }
        return -1;
    }
    static constexpr int columnAt(int x) noexcept {
        for(int column=0;column<Columns;++column) {
            const int left=FirstX+column*ColumnStep;
            if(x>=left&&x<left+CardWidth)return column;
        }
        return -1;
    }
    static constexpr ChromeRect favoriteTarget(int row,int column) noexcept {
        const auto bounds=card(row,column);
        if(bounds.width==0)return {};
        return {bounds.x+bounds.width-44,bounds.y,44,44};
    }
};

struct WidgetEditorLayout {
    static constexpr int FirstRowY = 188;
    static constexpr int RowStep = 52;
    static constexpr int RowHeight = 44;
    static constexpr int RowX = 294;
    static constexpr int RowWidth = 692;

    static constexpr ChromeRect closeButton() noexcept {
        return {900,108,88,34};
    }
    static constexpr ChromeRect closeTarget() noexcept {
        return {900,103,88,44};
    }
    static constexpr ChromeRect row(int index) noexcept {
        if(index<0)return {};
        return {RowX,FirstRowY+index*RowStep,RowWidth,RowHeight};
    }
    static constexpr ChromeRect decrementButton(int index) noexcept {
        if(index<0)return {};
        return {896,FirstRowY+index*RowStep+6,38,32};
    }
    static constexpr ChromeRect incrementButton(int index) noexcept {
        if(index<0)return {};
        return {940,FirstRowY+index*RowStep+6,38,32};
    }
    static constexpr ChromeRect decrementTarget(int index) noexcept {
        if(index<0)return {};
        return {893,FirstRowY+index*RowStep,44,44};
    }
    static constexpr ChromeRect incrementTarget(int index) noexcept {
        if(index<0)return {};
        return {937,FirstRowY+index*RowStep,44,44};
    }
    static constexpr int rowAt(int y,int rowCount) noexcept {
        if(rowCount<=0)return -1;
        for(int index=0;index<rowCount;++index) {
            const auto bounds=row(index);
            if(y>=bounds.y&&y<bounds.y+bounds.height)return index;
        }
        return -1;
    }
};

enum class ToolMenuAction : std::uint8_t {
    None, Library, Recent, Power, Arrange, Widgets, QuickSettings, Favorites, Diagnostics, Back
};

// The Tools menu is a 4x2 grid. Card paint and touch hit areas are identical.
struct ToolsMenuLayout {
    static constexpr int CardCount=8;
    static constexpr ChromeRect backButton{1050,130,96,44};
    static constexpr ChromeRect card(int index) noexcept {
        if(index<0||index>=CardCount)return {};
        return {136+(index%4)*256,218+(index/4)*164,244,136};
    }
    static constexpr int indexForAction(ToolMenuAction action) noexcept {
        const int value=static_cast<int>(action);
        return value>=static_cast<int>(ToolMenuAction::Library)&&
               value<=static_cast<int>(ToolMenuAction::Diagnostics)?value-1:-1;
    }
    static constexpr ToolMenuAction actionForIndex(int index) noexcept {
        return index>=0&&index<CardCount
            ?static_cast<ToolMenuAction>(index+1):ToolMenuAction::None;
    }
    static constexpr ToolMenuAction actionAt(int x,int y) noexcept {
        if(backButton.contains(x,y))return ToolMenuAction::Back;
        for(int index=0;index<CardCount;++index)
            if(card(index).contains(x,y))return actionForIndex(index);
        return ToolMenuAction::None;
    }
};

// Power Menu uses one shared geometry source for paint and touch. All
// interactive targets are at least 44 px high.
struct PowerMenuLayout {
    static constexpr ChromeRect surface{410,210,460,300};
    static constexpr ChromeRect backButton{780,232,52,44};
    static constexpr ChromeRect executeButton{590,430,248,44};
    static constexpr int RowCount=3;
    static constexpr ChromeRect row(int index) noexcept {
        if(index<0||index>=RowCount)return {};
        return {442,289+index*44,396,44};
    }
    static constexpr int rowAt(int x,int y) noexcept {
        for(int index=0;index<RowCount;++index)
            if(row(index).contains(x,y))return index;
        return -1;
    }
};

// Runtime Diagnostics exposes only Back and Refresh as touch actions. Keep
// their larger hit targets separate and inside the same modal surface.
struct DiagnosticsLayout {
    static constexpr ChromeRect surface{120,48,1040,624};
    static constexpr ChromeRect backButton{1000,68,144,48};
    static constexpr ChromeRect refreshButton{840,68,160,48};
};

// User Picker rows are 46 px high; painted rows may be inset, but the complete
// row remains the touch target so the inter-row breathing room is not lost.
struct UserPickerLayout {
    static constexpr ChromeRect surface{330,116,620,508};
    static constexpr ChromeRect backButton{844,132,76,44};
    static constexpr int FirstRowY=214;
    static constexpr int RowStep=46;
    static constexpr int RowHeight=46;
    static constexpr ChromeRect row(int index) noexcept {
        if(index<0)return {};
        return {370,FirstRowY+index*RowStep,540,RowHeight};
    }
    static constexpr int indexAt(int x,int y,int count) noexcept {
        if(count<=0)return -1;
        for(int index=0;index<count;++index)
            if(row(index).contains(x,y))return index;
        return -1;
    }
};

// Quick Settings has five rows. Brightness adjustment is restricted to the
// slider's enlarged target instead of treating every point in the row as a
// slider value.
struct QuickSettingsLayout {
    static constexpr ChromeRect surface{292,72,696,576};
    static constexpr ChromeRect backButton{878,90,84,44};
    static constexpr int RowCount=5;
    static constexpr ChromeRect row(int index) noexcept {
        if(index<0||index>=RowCount)return {};
        return {326,194+index*68,628,58};
    }
    static constexpr int rowAt(int x,int y) noexcept {
        for(int index=0;index<RowCount;++index)
            if(row(index).contains(x,y))return index;
        return -1;
    }
    static constexpr ChromeRect brightnessTrack{770,486,150,12};
    static constexpr ChromeRect brightnessTarget{754,473,184,44};
};

// Recent and Favorites share one list contract. A painted row is also its
// full 44 px touch target; the Favorites remove target is nested inside it.
struct ModalListLayout {
    static constexpr int FirstRowY=178;
    static constexpr int RowHeight=44;
    static constexpr int RowStep=44;
    static constexpr int VisibleRows=9;
    static constexpr ChromeRect list{278,FirstRowY,724,VisibleRows*RowStep};
    static constexpr ChromeRect backButton{838,106,78,44};
    static constexpr ChromeRect primaryButton{924,106,88,44};
    static constexpr ChromeRect row(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=VisibleRows)return {};
        return {list.x,FirstRowY+visibleRow*RowStep,list.width,RowHeight};
    }
    static constexpr ChromeRect favoriteRemoveTarget(int visibleRow) noexcept {
        const auto bounds=row(visibleRow);
        if(bounds.width==0)return {};
        return {bounds.x+bounds.width-44,bounds.y,44,44};
    }
    static constexpr int visibleRowAt(int x,int y) noexcept {
        if(!list.contains(x,y))return -1;
        const int index=(y-FirstRowY)/RowStep;
        return index>=0&&index<VisibleRows?index:-1;
    }
    static constexpr int itemIndexAt(int x,int y,int offset,int itemCount) noexcept {
        const int rowIndex=visibleRowAt(x,y);
        if(rowIndex<0||offset<0||itemCount<=0)return -1;
        const int index=offset+rowIndex;
        return index<itemCount?index:-1;
    }
    static constexpr int visibleCount(int itemCount,int offset) noexcept {
        if(itemCount<=0||offset<0||offset>=itemCount)return 0;
        const int remaining=itemCount-offset;
        return remaining<VisibleRows?remaining:VisibleRows;
    }
    static constexpr int offsetForSelection(int selected,int offset,int itemCount) noexcept {
        if(itemCount<=VisibleRows||itemCount<=0)return 0;
        const int maximumOffset=itemCount-VisibleRows;
        int result=offset<0?0:(offset>maximumOffset?maximumOffset:offset);
        if(selected<result)result=selected;
        else if(selected>=result+VisibleRows)result=selected-VisibleRows+1;
        return result<0?0:(result>maximumOffset?maximumOffset:result);
    }
};

// Cover thumbnails in Recent/Favorites use the same row contract as selection.
// A 36 px artwork square leaves a 14 px gutter before the text column.
struct ModalListArtworkLayout {
    static constexpr ChromeRect thumbnail(int visibleRow) noexcept {
        const auto bounds=ModalListLayout::row(visibleRow);
        if(bounds.width==0)return {};
        return {bounds.x+8,bounds.y+4,36,36};
    }
    static constexpr ChromeRect title(int visibleRow,int rightEdge=0) noexcept {
        const auto bounds=ModalListLayout::row(visibleRow);
        if(bounds.width==0)return {};
        const int right=rightEdge>0?rightEdge:bounds.x+bounds.width-8;
        return {bounds.x+58,bounds.y+4,std::max(0,right-(bounds.x+58)),36};
    }
};

enum class WorkspaceDockAction { None,SelectWorkspace,AddWorkspace,OpenWorkspaceMenu,OpenWorkspacePicker,ToggleEditMode };

struct ConfirmationDialogLayout {
    ChromeRect surface;
    ChromeRect primaryButton;
    ChromeRect secondaryButton;
    ChromeRect footer;
    int titleX{0},titleY{0};
    int subtitleX{0},subtitleY{0};
    int descriptionX{0},descriptionY{0};
    int primaryLabelX{0},primaryLabelY{0};
    int secondaryLabelX{0},secondaryLabelY{0};
};

inline constexpr ConfirmationDialogLayout WorkspaceDeleteConfirmationLayout{
    {360,242,560,240},
    {405,382,210,48},
    {635,382,240,48},
    {405,444,485,18},
    405,270,
    405,314,
    405,346,
    466,399,
    706,399
};

enum class LauncherHeaderAction : std::uint8_t {
    None, Gallery, Settings, ControllerSupport, Tools, UserProfile
};

// Drawn bounds and enlarged touch bounds for the persistent header share one
// source. The unused header rail still consumes taps so they cannot fall
// through and activate an underlying workspace tile.
struct LauncherHeaderLayout {
    static constexpr int ToolCount=3;
    static constexpr ChromeRect touchBand{0,16,1280,66};
    static constexpr ChromeRect toolButton(int index) noexcept {
        if(index<0||index>=ToolCount)return {};
        return {64+index*108,24,100,48};
    }
    static constexpr ChromeRect toolTarget(int index) noexcept {
        if(index<0||index>=ToolCount)return {};
        return {64+index*108,16,100,66};
    }
    static constexpr ChromeRect overflowButton{392,24,44,48};
    static constexpr ChromeRect overflowTarget{392,16,44,66};
    static constexpr ChromeRect userProfileButton{448,24,374,48};
    static constexpr ChromeRect userProfileTarget{448,16,374,66};
    static constexpr ChromeRect clockIndicator{832,24,370,48};

    static constexpr LauncherHeaderAction actionAt(int x,int y) noexcept {
        if(!touchBand.contains(x,y))return LauncherHeaderAction::None;
        for(int i=0;i<ToolCount;++i) {
            if(!toolTarget(i).contains(x,y))continue;
            switch(i) {
                case 0:return LauncherHeaderAction::Gallery;
                case 1:return LauncherHeaderAction::Settings;
                case 2:return LauncherHeaderAction::ControllerSupport;
                default:break;
            }
        }
        if(overflowTarget.contains(x,y))return LauncherHeaderAction::Tools;
        if(userProfileTarget.contains(x,y))return LauncherHeaderAction::UserProfile;
        return LauncherHeaderAction::None;
    }
};

enum class EmptyDesktopAction : std::uint8_t { None, AddApps, CreateWorkspace };
struct EmptyDesktopLayout {
    static constexpr ChromeRect surface{350,248,580,204};
    static constexpr ChromeRect iconBadge{386,276,50,50};
    static constexpr int titleX=456,titleY=276,titleRight=890;
    static constexpr int descriptionX=456,descriptionY=319,descriptionRight=890;
    static constexpr ChromeRect addAppsButton{386,376,206,48};
    static constexpr ChromeRect createWorkspaceButton{604,376,284,48};
    static constexpr EmptyDesktopAction actionAt(int x,int y) noexcept {
        if(addAppsButton.contains(x,y))return EmptyDesktopAction::AddApps;
        if(createWorkspaceButton.contains(x,y))return EmptyDesktopAction::CreateWorkspace;
        return EmptyDesktopAction::None;
    }
};

struct WorkspaceDockLayout {
    static constexpr int TabX=50,TabWidth=132,TabStep=142,VisibleTabCount=5,MaximumWorkspaceCount=12;
    // Intentionally broad for hold-to-drag and page-swipe continuity.
    static constexpr ChromeRect dragBand{0,638,1280,57};
    static constexpr ChromeRect addButton{770,641,52,48};
    static constexpr ChromeRect menuButton{832,641,52,48};
    static constexpr ChromeRect pagePicker{900,641,150,48};
    static constexpr ChromeRect editButton{1096,638,128,54};
    static constexpr ChromeRect surface(int style) noexcept {
        if(style==1)return {0,620,1280,100};
        if(style==2)return {28,630,1224,70};
        return {28,624,1224,82};
    }
    static constexpr ChromeRect tab(int slot,int style) noexcept {
        const int n=slot<0?0:slot;
        return {TabX+n*TabStep,style==1?642:641,TabWidth,style==1?42:(style==2?45:48)};
    }
    static constexpr int visibleStart(int active,int count,int dragStart=-1) noexcept {
        if(dragStart>=0)return dragStart;
        return std::max(0,std::min(active-2,std::max(0,count-VisibleTabCount)));
    }
    static constexpr int tabSlotAt(int x,int y,int style,int first,int count) noexcept {
        for(int slot=0;slot<VisibleTabCount;++slot) {
            if(first+slot>=count)break;
            if(tab(slot,style).contains(x,y))return slot;
        }
        return -1;
    }
    static constexpr ChromeRect dragTabTarget(int slot,int style) noexcept {
        const auto bounds=tab(slot,style);
        if(bounds.width<=0||bounds.height<=0)return {};
        return {bounds.x,dragBand.y,bounds.width,dragBand.height};
    }
    static constexpr int dragTabSlotAt(int x,int y,int style,int first,int count) noexcept {
        if(!dragBand.contains(x,y))return -1;
        for(int slot=0;slot<VisibleTabCount;++slot) {
            if(first+slot>=count)break;
            if(dragTabTarget(slot,style).contains(x,y))return slot;
        }
        return -1;
    }
    static constexpr WorkspaceDockAction actionAt(int x,int y,int style,int first,int count,
                                                   int maximum=MaximumWorkspaceCount) noexcept {
        if(tabSlotAt(x,y,style,first,count)>=0)return WorkspaceDockAction::SelectWorkspace;
        if(addButton.contains(x,y))return count<maximum?WorkspaceDockAction::AddWorkspace:WorkspaceDockAction::None;
        if(menuButton.contains(x,y))return WorkspaceDockAction::OpenWorkspaceMenu;
        if(pagePicker.contains(x,y))return WorkspaceDockAction::OpenWorkspacePicker;
        if(editButton.contains(x,y))return WorkspaceDockAction::ToggleEditMode;
        return WorkspaceDockAction::None;
    }
};

// Workspace menu actions share one semantic map and one 44 px row geometry.
enum class WorkspaceMenuAction : std::uint8_t {
    None=0, OpenWorkspace, MoveSelectedTile, CustomizeWorkspace,
    RenameWorkspace, DeleteWorkspace, Cancel
};
struct WorkspaceMenuLayout {
    static constexpr int ActionCount=6,FirstRowY=238,RowStep=46,RowHeight=44;
    static constexpr ChromeRect row(int index) noexcept {
        if(index<0||index>=ActionCount)return {};
        return {390,FirstRowY+index*RowStep,500,RowHeight};
    }
    static constexpr WorkspaceMenuAction actionAt(int x,int y) noexcept {
        for(int i=0;i<ActionCount;++i)
            if(row(i).contains(x,y))return static_cast<WorkspaceMenuAction>(i+1);
        return WorkspaceMenuAction::None;
    }
    static constexpr int indexOf(WorkspaceMenuAction action) noexcept {
        const int value=static_cast<int>(action);
        return value>=1&&value<=ActionCount?value-1:-1;
    }
};
struct WorkspacePickerLayout {
    static constexpr int VisibleRows=8,FirstRowY=168,RowStep=48,RowHeight=44,RowX=360,RowWidth=560;
    static constexpr ChromeRect cancelButton{744,590,176,44};
    static constexpr ChromeRect row(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=VisibleRows)return {};
        return {RowX,FirstRowY+visibleRow*RowStep,RowWidth,RowHeight};
    }
    static constexpr int visibleRowAt(int x,int y) noexcept {
        for(int i=0;i<VisibleRows;++i)if(row(i).contains(x,y))return i;
        return -1;
    }
    static constexpr int indexAt(int x,int y,int offset,int itemCount) noexcept {
        const int visible=visibleRowAt(x,y);
        if(visible<0||offset<0||itemCount<=0)return -1;
        const int index=offset+visible;
        return index<itemCount?index:-1;
    }
    static constexpr int offsetForSelection(int selected,int offset,int itemCount) noexcept {
        if(itemCount<=VisibleRows||itemCount<=0)return 0;
        const int maximum=itemCount-VisibleRows;
        int result=offset<0?0:(offset>maximum?maximum:offset);
        if(selected<result)result=selected;
        else if(selected>=result+VisibleRows)result=selected-VisibleRows+1;
        return result<0?0:(result>maximum?maximum:result);
    }
    static constexpr int visibleCount(int offset,int itemCount) noexcept {
        if(offset<0||itemCount<=offset)return 0;
        const int remaining=itemCount-offset;
        return remaining<VisibleRows?remaining:VisibleRows;
    }
};
struct WorkspaceAppearanceLayout {
    static constexpr int RowCount=7,FirstRowX=340,FirstRowY=216,RowStep=48,RowHeight=44,RowWidth=600;
    static constexpr ChromeRect closeButton{842,132,92,44};
    static constexpr ChromeRect row(int index) noexcept {
        if(index<0||index>=RowCount)return {};
        return {FirstRowX,FirstRowY+index*RowStep,RowWidth,RowHeight};
    }
    static constexpr int rowAt(int x,int y) noexcept {
        for(int i=0;i<RowCount;++i)if(row(i).contains(x,y))return i;
        return -1;
    }
    static constexpr ChromeRect decrementTarget(int index) noexcept {
        if(index<1||index>4)return {};
        return {832,FirstRowY+index*RowStep,44,44};
    }
    static constexpr ChromeRect incrementTarget(int index) noexcept {
        if(index<1||index>4)return {};
        return {880,FirstRowY+index*RowStep,44,44};
    }
    static constexpr ChromeRect decrementButton(int index) noexcept {
        if(index<1||index>4)return {};
        return {836,FirstRowY+index*RowStep+4,36,36};
    }
    static constexpr ChromeRect incrementButton(int index) noexcept {
        if(index<1||index>4)return {};
        return {884,FirstRowY+index*RowStep+4,36,36};
    }
};
inline constexpr int WorkspaceDeleteConfirmationInitialFocus=1; // Cancel
struct WorkspaceAppearanceResetConfirmationLayout {
    static constexpr ChromeRect surface{360,242,560,240};
    static constexpr ChromeRect resetButton{405,382,210,48};
    static constexpr ChromeRect cancelButton{635,382,240,48};
    static constexpr int initialFocus=1; // Cancel
};
struct MediaPickerLayout {
    static constexpr int VisibleRows=8,FirstRowY=166,RowStep=48,RowHeight=44;
    static constexpr ChromeRect backButton{930,82,92,44};
    static constexpr ChromeRect albumButton{782,82,132,44};
    static constexpr ChromeRect row(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=VisibleRows)return {};
        return {260,FirstRowY+visibleRow*RowStep,760,RowHeight};
    }
    static constexpr int visibleRowAt(int x,int y) noexcept {
        for(int i=0;i<VisibleRows;++i)if(row(i).contains(x,y))return i;
        return -1;
    }
    static constexpr int indexAt(int x,int y,int offset,int itemCount) noexcept {
        const int rowIndex=visibleRowAt(x,y);
        if(rowIndex<0||offset<0||itemCount<=0)return -1;
        const int index=offset+rowIndex;
        return index<itemCount?index:-1;
    }
    static constexpr int offsetForSelection(int selected,int offset,int itemCount) noexcept {
        if(itemCount<=VisibleRows||itemCount<=0)return 0;
        const int maximum=itemCount-VisibleRows;
        int result=offset<0?0:(offset>maximum?maximum:offset);
        if(selected<result)result=selected;
        else if(selected>=result+VisibleRows)result=selected-VisibleRows+1;
        return result<0?0:(result>maximum?maximum:result);
    }
    static constexpr int visibleCount(int offset,int itemCount) noexcept {
        if(offset<0||itemCount<=offset)return 0;
        const int remaining=itemCount-offset;
        return remaining<VisibleRows?remaining:VisibleRows;
    }
};

struct SteamGridDbLayout {
    static constexpr int MatchVisibleRows=8,MatchFirstY=198,MatchRowStep=47,MatchRowHeight=44;
    static constexpr int AssetVisibleRows=6,AssetFirstY=274,AssetRowStep=46,AssetRowHeight=44;
    static constexpr ChromeRect closeButton{1082,58,94,46};
    static constexpr ChromeRect matchSelectButton{842,574,160,46};
    static constexpr ChromeRect matchSearchButton{1016,574,136,46};
    static constexpr ChromeRect restoreButton{108,574,236,46};
    static constexpr ChromeRect titleSearchButton{358,574,178,46};
    static constexpr ChromeRect applyButton{854,574,318,46};
    static constexpr ChromeRect matchRow(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=MatchVisibleRows)return {};
        return {126,MatchFirstY+visibleRow*MatchRowStep,1028,MatchRowHeight};
    }
    static constexpr int matchRowAt(int x,int y) noexcept {
        for(int i=0;i<MatchVisibleRows;++i)if(matchRow(i).contains(x,y))return i;
        return -1;
    }
    static constexpr int matchIndexAt(int x,int y,int offset,int itemCount) noexcept {
        const int rowIndex=matchRowAt(x,y);
        if(rowIndex<0||offset<0||itemCount<=0)return -1;
        const int index=offset+rowIndex;
        return index<itemCount?index:-1;
    }
    static constexpr ChromeRect artworkTab(int index) noexcept {
        if(index<0||index>=4)return {};
        return {116+index*258,184,238,44};
    }
    static constexpr ChromeRect assetRow(int visibleRow) noexcept {
        if(visibleRow<0||visibleRow>=AssetVisibleRows)return {};
        return {124,AssetFirstY+visibleRow*AssetRowStep,350,AssetRowHeight};
    }
    static constexpr int assetRowAt(int x,int y) noexcept {
        for(int i=0;i<AssetVisibleRows;++i)if(assetRow(i).contains(x,y))return i;
        return -1;
    }
    static constexpr int assetIndexAt(int x,int y,int offset,int itemCount) noexcept {
        const int rowIndex=assetRowAt(x,y);
        if(rowIndex<0||offset<0||itemCount<=0)return -1;
        const int index=offset+rowIndex;
        return index<itemCount?index:-1;
    }
    static constexpr ChromeRect cachedTypeRow(int index) noexcept {
        if(index<0||index>=4)return {};
        return {126,290+index*48,340,44};
    }
};


enum class MotionMode : std::uint8_t { Full, Reduced, LowPerformance };
enum class MotionCurve : std::uint8_t { Linear, EaseOutCubic, EaseInOutCubic };

struct MotionTrack {
    float from{0.0f};
    float to{1.0f};
    std::uint32_t startedAt{0};
    std::uint32_t durationMs{0};
    MotionCurve curve{MotionCurve::EaseOutCubic};
};

inline const char* MotionModeSettingName(MotionMode mode) noexcept {
    switch(mode) {
        case MotionMode::Reduced:return "reduced";
        case MotionMode::LowPerformance:return "lowperformance";
        case MotionMode::Full:
        default:return "full";
    }
}

inline bool ParseMotionModeSetting(const char* value,MotionMode& result) noexcept {
    if(!value)return false;
    if(std::strcmp(value,"full")==0)result=MotionMode::Full;
    else if(std::strcmp(value,"reduced")==0)result=MotionMode::Reduced;
    else if(std::strcmp(value,"lowperformance")==0)result=MotionMode::LowPerformance;
    else return false;
    return true;
}

class MotionController {
public:
    void setMode(MotionMode mode) noexcept { mode_=mode; }
    MotionMode mode() const noexcept { return mode_; }

    std::uint32_t resolveDuration(std::uint32_t requestedMs) const noexcept {
        switch(mode_) {
            case MotionMode::Reduced:return 0;
            case MotionMode::LowPerformance:return std::min<std::uint32_t>(requestedMs,80);
            case MotionMode::Full:
            default:return requestedMs;
        }
    }

    MotionTrack begin(float from,float to,std::uint32_t now,std::uint32_t durationMs,
                      MotionCurve curve=MotionCurve::EaseOutCubic) const noexcept {
        return {from,to,now,resolveDuration(durationMs),curve};
    }

    float sample(const MotionTrack& track,std::uint32_t now) const noexcept {
        if(track.durationMs==0)return track.to;
        const std::uint32_t elapsed=now-track.startedAt;
        if(elapsed>=track.durationMs)return track.to;
        const float linear=static_cast<float>(elapsed)/static_cast<float>(track.durationMs);
        float eased=linear;
        switch(track.curve) {
            case MotionCurve::Linear:break;
            case MotionCurve::EaseInOutCubic:
                eased=linear<0.5f?4.0f*linear*linear*linear:
                    1.0f-((-2.0f*linear+2.0f)*(-2.0f*linear+2.0f)*
                          (-2.0f*linear+2.0f))/2.0f;
                break;
            case MotionCurve::EaseOutCubic:
            default: {
                const float inverse=1.0f-linear;
                eased=1.0f-inverse*inverse*inverse;
                break;
            }
        }
        return track.from+(track.to-track.from)*eased;
    }

    bool active(const MotionTrack& track,std::uint32_t now) const noexcept {
        return track.durationMs>0&&static_cast<std::uint32_t>(now-track.startedAt)<track.durationMs;
    }

private:
    MotionMode mode_{MotionMode::Full};
};

} // namespace desknx::ui
