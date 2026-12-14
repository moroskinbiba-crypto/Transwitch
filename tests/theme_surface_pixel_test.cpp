#include "UiComponents.hpp"
#include <desknx/ThemeModule.hpp>

#include <cassert>\n#include <cstddef>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace {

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

bool sameRgb(Pixel p, SDL_Color c) {
    return p.r == c.r && p.g == c.g && p.b == c.b;
}

void clear(SDL_Renderer* renderer, SDL_Color color) {
    assert(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE) == 0);
    assert(SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a) == 0);
    assert(SDL_RenderClear(renderer) == 0);
    assert(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) == 0);
}

} // namespace

int main() {
    using namespace desknx::ui;

    constexpr int Width = 640;
    constexpr int Height = 360;
    constexpr SDL_Color Canvas{9, 15, 24, 255};
    constexpr SDL_Color Content{30, 42, 58, 255};
    constexpr SDL_Color Edge{120, 160, 190, 160};
    constexpr SDL_Color Accent{111, 190, 225, 255};

    assert(SDL_Init(0) == 0);
    SDL_Surface* canvas = SDL_CreateRGBSurfaceWithFormat(
        0, Width, Height, 32, SDL_PIXELFORMAT_RGBA32);
    assert(canvas);
    SDL_Renderer* renderer = SDL_CreateSoftwareRenderer(canvas);
    assert(renderer);
    assert(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) == 0);

    UiComponents ui;
    ui.bind(nullptr, renderer);
    mkdir("/tmp/desknx-visual-regression", 0777);

    Pixel panelCenters[2]{};
    Pixel buttonCenters[2]{};
    Pixel headerCenters[2]{};

    for (int index = 0; index < 2; ++index) {
        const auto& theme = ThemeRegistry::at(static_cast<std::size_t>(index));
        ui.setThemeModule(theme, ColorToken{Accent.r, Accent.g, Accent.b, Accent.a});
        clear(renderer, Canvas);

        // These are actual shared component paint calls, not token-only
        // assertions: the software renderer captures the visible result.
        const SDL_Rect panel{32, 32, 250, 130};
        assert(ui.surface(panel, Content, Edge, 18, true, 255));
        const SDL_Rect button{330, 48, 170, 56};
        assert(ui.button(button, ButtonVariant::Solid,
            ButtonState{true, true, false}, Content, Edge, 10, Accent));

        const auto header = theme.chromeStyle(ThemeChromeRole::HeaderBand, 0, false,\n            ColorToken{Accent.r, Accent.g, Accent.b, Accent.a});
        const SDL_Rect headerBounds{32, 210, 568, 70};
        assert(ui.chromeSurface(headerBounds, header, 255));
        if (header.accentLine) assert(ui.chromeAccentLine(headerBounds, header));

        SDL_RenderPresent(renderer);
        panelCenters[index] = pixelAt(canvas, panel.x + panel.w / 2, panel.y + panel.h / 2);
        buttonCenters[index] = pixelAt(canvas, button.x + button.w / 2, button.y + button.h / 2);
        headerCenters[index] = pixelAt(canvas, headerBounds.x + headerBounds.w / 2,
                                       headerBounds.y + headerBounds.h / 2);

        char path[160]{};
        std::snprintf(path, sizeof(path),
            "/tmp/desknx-visual-regression/theme-surfaces-%d.bmp", index);
        assert(SDL_SaveBMP(canvas, path) == 0);

        if (index == 0) {
            // Windows 98 is an opaque silver workspace, not a transparent
            // recolour of the modern theme.
            assert(panelCenters[index].r == 192);
            assert(panelCenters[index].g == 192);
            assert(panelCenters[index].b == 192);
            // Raised panel top edge is bright; the bottom edge is darker.
            const Pixel top = pixelAt(canvas, panel.x + 5, panel.y);
            const Pixel bottom = pixelAt(canvas, panel.x + 5, panel.y + panel.h - 1);
            assert(top.r == 255 && top.g == 255 && top.b == 255);
            assert(bottom.r == 128 && bottom.g == 128 && bottom.b == 128);
        } else {
            // SOCOMA glass is layered over the canvas: it must neither be an
            // opaque Windows panel nor disappear into the background.
            assert(!sameRgb(panelCenters[index], SDL_Color{192,192,192,255}));
            assert(!sameRgb(panelCenters[index], Canvas));
            assert(!sameRgb(buttonCenters[index], Canvas));
        }
    }

    assert(panelCenters[0].r != panelCenters[1].r ||
           panelCenters[0].g != panelCenters[1].g ||
           panelCenters[0].b != panelCenters[1].b);
    assert(buttonCenters[0].r != buttonCenters[1].r ||
           buttonCenters[0].g != buttonCenters[1].g ||
           buttonCenters[0].b != buttonCenters[1].b);
    assert(headerCenters[0].r != headerCenters[1].r ||
           headerCenters[0].g != headerCenters[1].g ||
           headerCenters[0].b != headerCenters[1].b);

    ui.bind(nullptr, nullptr);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(canvas);
    SDL_Quit();
    std::puts("theme surface SDL pixel regression: PASS");
    return 0;
}
