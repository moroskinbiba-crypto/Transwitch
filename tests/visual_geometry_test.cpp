#include <desknx/VisualGeometry.hpp>
#include <desknx/VisualContracts.hpp>
#include <desknx/DottedGrid.hpp>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

using desknx::visual::geometry::MaxRoundedFillSpans;
using desknx::visual::geometry::SpanRect;
using desknx::visual::geometry::roundedFillSpans;

int main() {
    // The enlarged 6x3 desktop grid fills the available workspace without
    // colliding with the action footer. Paint and touch share these exact bounds.
    {
        using Grid=desknx::ui::HomeWorkspaceGridLayout;
        using Footer=desknx::ui::WorkspaceFooterLayout;
        assert(Grid::Columns==6&&Grid::Rows==3);
        assert(Grid::Right()==1215&&Grid::Right()<=1280);
        assert(Grid::Bottom()==542);
        assert(Grid::Bottom()<Footer::surface.y);
        assert(Grid::Left==65&&Grid::Top==134);
        assert(Grid::CellWidth==180&&Grid::CellHeight==128);
        assert(Grid::GapX==14&&Grid::GapY==12);
        const auto first=Grid::cell(0,0);
        const auto last=Grid::cell(5,2);
        assert(first.x==65&&first.y==134&&first.width==180&&first.height==128);
        assert(last.x+last.width==Grid::Right());
        assert(last.y+last.height==Grid::Bottom());
        const auto wide=Grid::tile(1,1,2,1);
        assert(wide.x==259&&wide.y==274&&wide.width==374&&wide.height==128);
        const auto tall=Grid::tile(2,0,1,2);
        assert(tall.width==180&&tall.height==268);
        assert(Grid::tile(-1,0,1,1).width==0);
        assert(Grid::tile(5,0,2,1).width==0);
        assert(Grid::tile(0,2,1,2).height==0);
        for(int row=0;row<Grid::Rows;++row) {
            for(int column=0;column<Grid::Columns;++column) {
                const auto cell=Grid::cell(column,row);
                assert(cell.width==Grid::CellWidth&&cell.height==Grid::CellHeight);
                assert(cell.x>=Grid::Left&&cell.y>=Grid::Top);
                assert(cell.x+cell.width<=Grid::Right());
                assert(cell.y+cell.height<=Grid::Bottom());
            }
        }
        using Badges=desknx::ui::HomeTileBadgeLayout;
        const auto homebrew=Badges::homebrewBadge;
        const auto favorite=Badges::favoriteBadge(Grid::CellWidth-2);
        const auto viewport=desknx::ui::ChromeRect{0,0,Grid::CellWidth-2,
                                                    Grid::CellHeight-2};
        assert(homebrew.inside(viewport));
        assert(favorite.inside(viewport));
        assert(Badges::homebrewAndFavoriteFit(viewport.width));
        assert(homebrew.x+homebrew.width<=favorite.x);
        assert(Badges::favoriteBadgeLeading().inside(viewport));
        assert(Badges::favoriteBadge(120).width==0);
        using Ribbons=desknx::ui::HomeArtworkFallbackLayout;
        assert(Ribbons::RibbonCount==4);
        const auto ribbonViewport=desknx::ui::ChromeRect{
            0,0,Grid::CellWidth-2,Grid::CellHeight-2};
        const auto inner=Ribbons::innerBounds(
            ribbonViewport.width,ribbonViewport.height,12);
        assert(inner.x>=10&&inner.y>=10);
        assert(inner.x+inner.width<=ribbonViewport.width);
        assert(inner.y+inner.height<=ribbonViewport.height);
        for(int i=0;i<Ribbons::RibbonCount;++i) {
            const auto ribbon=Ribbons::ribbon(
                ribbonViewport.width,ribbonViewport.height,12,i);
            assert(ribbon.valid());
            assert(ribbon.x1>=inner.x&&ribbon.x2<=inner.x+inner.width);
            assert(ribbon.y1>=inner.y&&ribbon.y1<=inner.y+inner.height);
            assert(ribbon.y2>=inner.y&&ribbon.y2<=inner.y+inner.height);
            assert(ribbon.thickness>0&&ribbon.alpha>0&&ribbon.alpha<=255);
        }
        assert(!Ribbons::ribbon(32,32,12,0).valid());
        assert(!Ribbons::ribbon(178,126,12,99).valid());
    }

    // Home context controls remain clear of the dock and provide full-size
    // touch targets for the normal and widget-specific action sets.
    {
        using desknx::ui::WorkspaceFooterLayout;
        assert(WorkspaceFooterLayout::surface.y==548);
        assert(WorkspaceFooterLayout::surface.y+WorkspaceFooterLayout::surface.height==614);
        assert(WorkspaceFooterLayout::statusLabel.inside(WorkspaceFooterLayout::surface));
        assert(WorkspaceFooterLayout::globalHintLabel.inside(WorkspaceFooterLayout::surface));
        for(int i=0;i<4;++i) {
            const auto button=WorkspaceFooterLayout::hintButton(i);
            assert(button.width==140&&button.height==44);
            assert(button.y==559);
            assert(button.x>=642&&button.x+button.width<=1230);
        }
        for(int i=0;i<3;++i) {
            const auto button=WorkspaceFooterLayout::widgetActionButton(i);
            assert(button.width==120&&button.height==44);
            assert(button.y==559);
            assert(button.x>=842&&button.x+button.width<=1230);
        }
        assert(WorkspaceFooterLayout::widgetSettingsButton.height==44);
        assert(WorkspaceFooterLayout::tileSizeDecreaseButton.height==44);
        assert(WorkspaceFooterLayout::tileSizeIncreaseButton.height==44);
        assert(WorkspaceFooterLayout::removeTileButton.height==44);
    }

    // The editor's dotted borders are a deterministic rect list, suitable
    // for one SDL_RenderFillRects batch per frame.
    {
        std::vector<SpanRect> rects;
        const std::size_t count=desknx::ui::forEachDottedCellRect(
            10,20,25,25,[&](int x,int y,int w,int h){rects.push_back({x,y,w,h});});
        assert(count==rects.size()&&count>0);
        assert(rects.front().x==10&&rects.front().y==20);
        assert(rects.front().w==6&&rects.front().h==2);
        assert(desknx::ui::forEachDottedCellRect(0,0,0,20,[](int,int,int,int){})==0);
        assert(desknx::ui::forEachDottedCellRect(0,0,20,-1,[](int,int,int,int){})==0);
    }

    // Small visual controls receive a larger invisible hit target without
    // changing their painted geometry.
    {
        using desknx::visual::geometry::makeHitTarget;
        const SpanRect viewport{0, 0, 1280, 720};
        const SpanRect visual{100, 100, 24, 28};
        const SpanRect hit = makeHitTarget(visual, 44, 44, viewport);
        assert(hit.w == 44 && hit.h == 44);
        assert(hit.x <= visual.x && hit.y <= visual.y);
        assert(hit.x + hit.w >= visual.x + visual.w);
        assert(hit.y + hit.h >= visual.y + visual.h);

        const SpanRect edgeVisual{0, 0, 18, 18};
        const SpanRect edgeHit = makeHitTarget(edgeVisual, 44, 44, viewport);
        assert(edgeHit.x == 0 && edgeHit.y == 0);
        assert(edgeHit.w == 44 && edgeHit.h == 44);

        const SpanRect narrowViewport{0, 0, 30, 20};
        const SpanRect clipped = makeHitTarget(
            SpanRect{4, 3, 10, 8}, 44, 44, narrowViewport);
        assert(clipped.x == 0 && clipped.y == 0);
        assert(clipped.w == 30 && clipped.h == 20);

        assert(makeHitTarget(SpanRect{0, 0, 0, 10}, 44, 44, viewport).w == 0);
    }

    SpanRect spans[MaxRoundedFillSpans]{};
    std::size_t count = roundedFillSpans(7, 11, 100, 40, 0, spans, MaxRoundedFillSpans);
    assert(count == 1);
    assert(spans[0].x == 7 && spans[0].y == 11);
    assert(spans[0].w == 100 && spans[0].h == 40);
    assert(roundedFillSpans(0, 0, 0, 20, 8, spans, MaxRoundedFillSpans) == 0);
    assert(roundedFillSpans(0, 0, 20, -1, 8, spans, MaxRoundedFillSpans) == 0);
    assert(roundedFillSpans(0, 0, 20, 20, 8, nullptr, 0) == 0);

    for (int width = 1; width <= 96; ++width) {
        for (int height = 1; height <= 72; ++height) {
            for (int radius = -2; radius <= 24; ++radius) {
                count = roundedFillSpans(13, 17, width, height, radius,
                    spans, MaxRoundedFillSpans);
                assert(count <= MaxRoundedFillSpans);
                for (std::size_t i = 0; i < count; ++i) {
                    const SpanRect& r = spans[i];
                    assert(r.w > 0 && r.h > 0);
                    assert(r.x >= 13 && r.y >= 17);
                    assert(r.x + r.w <= 13 + width);
                    assert(r.y + r.h <= 17 + height);
                }
            }
        }
    }

    count = roundedFillSpans(10, 20, 120, 60, 10, spans, MaxRoundedFillSpans);
    assert(count == 21);
    for (std::size_t i = 0; i < 10; ++i) {
        const SpanRect& top = spans[1 + i * 2];
        const SpanRect& bottom = spans[2 + i * 2];
        assert(top.x == bottom.x && top.w == bottom.w && top.h == bottom.h);
        assert(top.y + bottom.y + top.h == 2 * 20 + 60);
    }

    // Batched spans must paint exactly the same pixels as the old scanline
    // implementation, including narrow and degenerate card dimensions.
    for (int width = 1; width <= 48; ++width) {
        for (int height = 1; height <= 40; ++height) {
            for (int radius = 0; radius <= 16; ++radius) {
                unsigned char expected[48 * 40]{};
                unsigned char actual[48 * 40]{};
                const int corner = std::max(
                    0, std::min(radius, std::min(width / 2, height / 2)));
                if (height > corner * 2) {
                    for (int py = corner; py < height - corner; ++py)
                        for (int px = 0; px < width; ++px)
                            expected[py * width + px] = 1;
                }
                for (int row = 0; row < corner; ++row) {
                    const double dy = static_cast<double>(corner - row);
                    const int inset = static_cast<int>(std::ceil(
                        static_cast<double>(corner) - std::sqrt(std::max(
                            0.0, static_cast<double>(corner * corner) - dy * dy))));
                    for (int px = inset; px < width - inset; ++px) {
                        expected[row * width + px] = 1;
                        expected[(height - 1 - row) * width + px] = 1;
                    }
                }

                count = roundedFillSpans(0, 0, width, height, radius,
                    spans, MaxRoundedFillSpans);
                for (std::size_t i = 0; i < count; ++i) {
                    const SpanRect& r = spans[i];
                    for (int py = r.y; py < r.y + r.h; ++py)
                        for (int px = r.x; px < r.x + r.w; ++px)
                            actual[py * width + px] = 1;
                }
                for (int py = 0; py < height; ++py)
                    for (int px = 0; px < width; ++px)
                        assert(actual[py * width + px] == expected[py * width + px]);
            }
        }
    }

    SpanRect shortBuffer[2]{};
    assert(roundedFillSpans(0, 0, 80, 40, 10, shortBuffer, 2) == 2);
    std::cout << "Visual geometry tests passed\n";
    return 0;
}
