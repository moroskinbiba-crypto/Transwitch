#include "UiComponents.hpp"
#include <desknx/ThemeModule.hpp>
#include <desknx/VisualTokens.hpp>

#include <cassert>
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace {

using namespace desknx::ui;

struct Pixel { Uint8 r{}, g{}, b{}, a{}; };

Pixel pixelAt(SDL_Surface* surface, int x, int y) {
    assert(surface && x >= 0 && x < surface->w && y >= 0 && y < surface->h);
    if (SDL_MUSTLOCK(surface)) assert(SDL_LockSurface(surface) == 0);
    const auto* row = static_cast<const Uint8*>(surface->pixels) +
        static_cast<std::size_t>(y) * static_cast<std::size_t>(surface->pitch);
    Uint32 packed = 0;
    std::memcpy(&packed, row + static_cast<std::size_t>(x) *
        static_cast<std::size_t>(surface->format->BytesPerPixel), sizeof(packed));
    Pixel p{};
    SDL_GetRGBA(packed, surface->format, &p.r, &p.g, &p.b, &p.a);
    if (SDL_MUSTLOCK(surface)) SDL_UnlockSurface(surface);
    return p;
}

bool sameRgb(Pixel p, ColorToken c) {
    return p.r == c.r && p.g == c.g && p.b == c.b;
}

void clear(SDL_Renderer* renderer, ColorToken color) {
    assert(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE) == 0);
    assert(SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a) == 0);
    assert(SDL_RenderClear(renderer) == 0);
    assert(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) == 0);
}

ThemeChromeStyle chrome(const ThemeModule& theme, ThemeChromeRole role,
                        bool active, ColorToken accent) {
    assert(theme.chromeStyle);
    return theme.chromeStyle(role, 0, active, accent);
}

void drawRole(UiComponents& ui, const ThemeModule& theme, ThemeChromeRole role,
              SDL_Rect bounds, bool active, ColorToken accent) {
    const auto style = chrome(theme, role, active, accent);
    if (style.drawSurface) assert(ui.chromeSurface(bounds, style, 255));
    if (style.accentLine) assert(ui.chromeAccentLine(bounds, style));
}

} // namespace

int main() {
    using namespace desknx::ui;

    constexpr int Width = 1280;
    constexpr int Height = 720;
    constexpr ColorToken Accent{111, 190, 225, 255};

    assert(SDL_Init(0) == 0);
    SDL_Surface* canvas = SDL_CreateRGBSurfaceWithFormat(
        0, Width, Height, 32, SDL_PIXELFORMAT_RGBA32);
    assert(canvas);
    SDL_Renderer* renderer = SDL_CreateSoftwareRenderer(canvas);
    assert(renderer);
    assert(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) == 0);
    assert(mkdir("/tmp/desknx-visual-regression", 0777) == 0 ||
           errno == EEXIST);

    UiComponents ui;
    ui.bind(nullptr, renderer);

    Pixel headerCenters[2]{};
    Pixel titlebarCenters[2]{};
    Pixel libraryHeaderCenters[2]{};
    Pixel selectedCenters[2]{};
    Pixel dangerCenters[2]{};
    Pixel widgetMetricCenters[2]{};

    for (int index = 0; index < 2; ++index) {
        const auto& theme = ThemeRegistry::at(static_cast<std::size_t>(index));
        const DesignSystem design = theme.createDesignSystem(Accent);
        ui.setThemeModule(theme, Accent);
        clear(renderer, design.colors.canvas);

        // Render a 1280x720 theme specimen using the same shared component
        // painter used by the launcher. Each card is tagged by its role in
        // the deterministic layout below; no mock screen state is involved.
        drawRole(ui, theme, ThemeChromeRole::HeaderBand,
                 SDL_Rect{24, 20, 1232, 60}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::HeaderBrand,
                 SDL_Rect{36, 28, 54, 44}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::HeaderTool,
                 SDL_Rect{120, 28, 164, 44}, true, Accent);
        drawRole(ui, theme, ThemeChromeRole::HeaderProfile,
                 SDL_Rect{1060, 28, 180, 44}, false, Accent);

        drawRole(ui, theme, ThemeChromeRole::WorkspaceFrame,
                 SDL_Rect{24, 100, 1232, 390}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::WorkspaceTitlebar,
                 SDL_Rect{26, 102, 1228, 30}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::WorkspaceGrid,
                 SDL_Rect{38, 142, 1204, 336}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::EmptyCell,
                 SDL_Rect{56, 160, 180, 92}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::WidgetSurface,
                 SDL_Rect{254, 160, 260, 140}, true, Accent);
        drawRole(ui, theme, ThemeChromeRole::WidgetMetricSurface,
                 SDL_Rect{254, 312, 260, 72}, true, Accent);

        drawRole(ui, theme, ThemeChromeRole::LibraryHeader,
                 SDL_Rect{536, 160, 330, 54}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::LibraryListSurface,
                 SDL_Rect{536, 226, 330, 174}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::LibraryDetailSurface,
                 SDL_Rect{884, 160, 340, 240}, false, Accent);

        drawRole(ui, theme, ThemeChromeRole::SettingsCategory,
                 SDL_Rect{56, 414, 250, 54}, true, Accent);
        drawRole(ui, theme, ThemeChromeRole::SettingsRow,
                 SDL_Rect{324, 414, 350, 54}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::ToolsMenuCard,
                 SDL_Rect{694, 414, 250, 54}, true, Accent);
        drawRole(ui, theme, ThemeChromeRole::DialogDestructiveAction,
                 SDL_Rect{964, 414, 260, 54}, true, Accent);

        drawRole(ui, theme, ThemeChromeRole::DockSurface,
                 SDL_Rect{356, 622, 568, 70}, false, Accent);
        drawRole(ui, theme, ThemeChromeRole::DockTab,
                 SDL_Rect{370, 634, 132, 46}, true, Accent);

        SDL_RenderPresent(renderer);

        headerCenters[index] = pixelAt(canvas, 620, 50);
        titlebarCenters[index] = pixelAt(canvas, 640, 116);
        libraryHeaderCenters[index] = pixelAt(canvas, 700, 187);
        selectedCenters[index] = pixelAt(canvas, 819, 441);
        dangerCenters[index] = pixelAt(canvas, 1094, 441);
        widgetMetricCenters[index] = pixelAt(canvas, 384, 348);

        char output[160]{};
        std::snprintf(output, sizeof(output),
            "/tmp/desknx-visual-regression/theme-1280x720-%s.bmp",
            index == 0 ? "windows98" : "socoma");
        assert(SDL_SaveBMP(canvas, output) == 0);

        if (index == 0) {
            // Windows 98 must retain the opaque, square classic grammar.
            assert(sameRgb(headerCenters[index], design.colors.surface));
            assert(titlebarCenters[index].r == 0 &&
                   titlebarCenters[index].g == 0 &&
                   titlebarCenters[index].b == 128);
            // Flat semantic headers must retain their own role color instead
            // of falling back to the global silver panel surface.
            assert(libraryHeaderCenters[index].r == 0 &&
                   libraryHeaderCenters[index].g == 0 &&
                   libraryHeaderCenters[index].b == 128);
            assert(dangerCenters[index].r == 128 &&
                   dangerCenters[index].g == 0);
            // Classic widget metrics are white sunken wells inside the
            // surrounding silver widget surface.
            assert(sameRgb(widgetMetricCenters[index],ColorToken{255,255,255,255}));
            const Pixel top = pixelAt(canvas, 30, 20);
            const Pixel bottom = pixelAt(canvas, 30, 79);
            assert(top.r == 255 && top.g == 255 && top.b == 255);
            assert(bottom.r == 128 && bottom.g == 128 && bottom.b == 128);
        } else {
            // SOCOMA surfaces blend over an ink canvas and remain visually
            // separate from the retro silver/navy treatment. The glass title
            // strip must actually paint a surface distinct from the canvas.
            assert(!sameRgb(headerCenters[index], design.colors.canvas));
            assert(!sameRgb(headerCenters[index], design.colors.surface));
            assert(!sameRgb(titlebarCenters[index], design.colors.canvas));
            assert(!sameRgb(titlebarCenters[index], ColorToken{0,0,128,255}));
            assert(!sameRgb(dangerCenters[index], design.colors.canvas));
            assert(!sameRgb(selectedCenters[index], design.colors.canvas));
            // SOCOMA metric cells use a separate inset-glass material,
            // not the outer widget panel or the desktop canvas.
            assert(!sameRgb(widgetMetricCenters[index], design.colors.canvas));
            assert(!sameRgb(widgetMetricCenters[index], design.colors.surface));
        }
    }

    assert(headerCenters[0].r != headerCenters[1].r ||
           headerCenters[0].g != headerCenters[1].g ||
           headerCenters[0].b != headerCenters[1].b);
    assert(titlebarCenters[0].r != titlebarCenters[1].r ||
           titlebarCenters[0].g != titlebarCenters[1].g ||
           titlebarCenters[0].b != titlebarCenters[1].b);
    assert(dangerCenters[0].r != dangerCenters[1].r ||
           dangerCenters[0].g != dangerCenters[1].g ||
           dangerCenters[0].b != dangerCenters[1].b);

    ui.bind(nullptr, nullptr);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(canvas);
    SDL_Quit();
    std::puts("theme surface SDL pixel regression: PASS");
    return 0;
}
