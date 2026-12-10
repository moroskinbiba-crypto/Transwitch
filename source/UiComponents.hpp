#pragma once

#include <SDL2/SDL.h>
#include <desknx/UiComponentRules.hpp>
#include <desknx/DesignSystem.hpp>
#include "VisualEngine.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace desknx::ui {

class UiComponents final {
public:
    void bind(desknx::visual::VisualEngine* engine, SDL_Renderer* renderer) noexcept {
        engine_ = engine;
        renderer_ = renderer;
    }

    void setDesignSystem(const DesignSystem& system) noexcept {
        design_ = normalizeDesignSystem(system);
        tokens_ = design_.colors;
    }

    const DesignSystem& designSystem() const noexcept { return design_; }

    // Compatibility adapter for older call sites. New code should provide the
    // complete semantic system once per frame instead of piecemeal colors.
    void setThemeTokens(const ThemeTokens& tokens) noexcept {
        tokens_ = normalizeThemeTokens(tokens);
        design_.colors = tokens_;
        design_.glassSurfaces = tokens_.glassMaterials;
        design_.classicChrome = !tokens_.glassMaterials;
    }

    const ThemeTokens& themeTokens() const noexcept { return tokens_; }

    bool surface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                 int radius, bool shadow = true, int opacity = 255) {
        return materialSurface(bounds, fill, edge, SurfaceMaterial::Glass,
                               radius, shadow, opacity);
    }

    // One painting contract for all translucent panels. Glass is a tinted,
    // layered SDL material with a cached highlight ramp; it intentionally does
    // not sample/blur the framebuffer. That expensive effect remains a separate
    // hardware-validated renderer capability, not a per-frame readback.
    bool materialSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                         SurfaceMaterial material, int radius,
                         bool shadow = true, int opacity = 255) {
        if (!valid(bounds)) return false;

        const bool glass = design_.glassSurfaces && tokens_.glassMaterials &&
            material != SurfaceMaterial::Solid;
        const ColorToken materialColor =
            material == SurfaceMaterial::ElevatedGlass ? tokens_.surfaceElevated :
            material == SurfaceMaterial::Inset ? tokens_.surfaceInset : tokens_.surface;
        const int opacityScale = clampToken(opacity, 0, 255);

        if (glass) {
            // Blend call-site colors into the theme material instead of
            // allowing each screen to invent a disconnected surface tint.
            // Status/accent colors remain visible through the smaller mix.
            const unsigned int tintAmount =
                material == SurfaceMaterial::ElevatedGlass ? 48u :
                material == SurfaceMaterial::Inset ? 72u : 36u;
            const auto blend = [tintAmount](Uint8 source, Uint8 target) {
                return static_cast<Uint8>(
                    (static_cast<unsigned int>(source) * (255u - tintAmount) +
                     static_cast<unsigned int>(target) * tintAmount + 127u) / 255u);
            };
            fill.r = blend(fill.r, materialColor.r);
            fill.g = blend(fill.g, materialColor.g);
            fill.b = blend(fill.b, materialColor.b);
            edge.r = blend(edge.r, tokens_.edge.r);
            edge.g = blend(edge.g, tokens_.edge.g);
            edge.b = blend(edge.b, tokens_.edge.b);

            // Material opacity is capped by semantic tokens, while the
            // user's surface-opacity setting remains an independent multiplier.
            fill.a = scaleAlpha(scaleAlpha(fill.a, materialColor.a), opacityScale);
            if (material == SurfaceMaterial::Inset)
                fill.a = scaleAlpha(fill.a, 210);
            edge.a = std::max(edge.a, tokens_.edge.a);
            edge.a = scaleAlpha(edge.a, opacityScale);
        } else {
            fill.a = scaleAlpha(fill.a, opacityScale);
            edge.a = scaleAlpha(edge.a, opacityScale);
        }

        if (shadow && material != SurfaceMaterial::Inset &&
            tokens_.shadow.a > 0) {
            SDL_Color shade = toSdlColor(tokens_.shadow);
            shade.a = scaleAlpha(shade.a, opacityScale);
            if (engine_ && engine_->ready()) {
                // Optional shadow failure never suppresses the panel itself.
                (void)engine_->drawRoundedShadow(bounds, radius, shade,
                    material == SurfaceMaterial::ElevatedGlass ? 8 : 6);
            } else if (!glass) {
                shade.a = scaleAlpha(shade.a, 180);
                (void)fillRounded(bounds.x, bounds.y + 4, bounds.w, bounds.h,
                                  radius, shade);
            }
        }

        bool ok = fillRounded(bounds.x, bounds.y, bounds.w, bounds.h,
                              radius, fill);

        if (glass && material != SurfaceMaterial::Inset) {
            // The one-pixel highlight is a cached texture ramp; it is reused
            // for every glass panel and does not allocate textures per panel.
            SDL_Color top = toSdlColor(tokens_.surfaceHighlightStart);
            SDL_Color bottom = toSdlColor(tokens_.surfaceHighlightEnd);
            top.a = scaleAlpha(top.a, opacityScale);
            bottom.a = scaleAlpha(bottom.a, opacityScale);
            if (engine_ && engine_->ready()) {
                if (!engine_->drawLinearGradient(bounds, top, bottom,
                        desknx::visual::VisualEngine::GradientAxis::Vertical)) {
                    const SDL_Rect sheen{bounds.x + 1, bounds.y + 1,
                        std::max(0, bounds.w - 2), std::min(2, std::max(0, bounds.h - 2))};
                    if (sheen.w > 0 && sheen.h > 0) {
                        SDL_Color fallback = top;
                        ok = fillRect(sheen.x, sheen.y, sheen.w, sheen.h, fallback) && ok;
                    }
                }
            } else {
                const SDL_Rect sheen{bounds.x + 1, bounds.y + 1,
                    std::max(0, bounds.w - 2), std::min(2, std::max(0, bounds.h - 2))};
                if (sheen.w > 0 && sheen.h > 0) {
                    SDL_Color fallback = top;
                    ok = fillRect(sheen.x, sheen.y, sheen.w, sheen.h, fallback) && ok;
                }
            }
        }

        // Separate outside stroke and inner hairline produce depth without
        // tinting the panel interior. Classic Windows panels never enter this
        // path because their design system disables glass.
        SDL_Color outerEdge = edge;
        if (glass && outerEdge.a == 0) outerEdge = toSdlColor(tokens_.edge);
        ok = outlineRounded(bounds.x, bounds.y, bounds.w, bounds.h,
                            radius, outerEdge) && ok;
        if (glass && material != SurfaceMaterial::Inset &&
            bounds.w > 3 && bounds.h > 3) {
            SDL_Color inner = toSdlColor(tokens_.surfaceInnerEdge);
            inner.a = scaleAlpha(inner.a, opacityScale);
            ok = outlineRounded(bounds.x + 1, bounds.y + 1,
                bounds.w - 2, bounds.h - 2, std::max(0, radius - 1), inner) && ok;
        }
        return ok;
    }

    // Shared shell for every workspace widget. Focus glow is drawn before the
    // surface, so it remains a restrained halo and never obscures widget data.
    bool widgetSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                       SDL_Color accent, bool focused, int opacity = 255) {
        if (!valid(bounds)) return false;
        bool ok = true;
        if (focused && engine_ && engine_->ready()) {
            SDL_Color glow = accent;
            glow.a = scaleAlpha(glow.a, scaleAlpha(tokens_.glowOpacity, opacity));
            const int glowWidth = std::max(24, bounds.w / 2);
            const SDL_Rect glowBounds{
                bounds.x + (bounds.w - glowWidth) / 2,
                bounds.y - 12,
                glowWidth,
                std::max(24, bounds.h / 3)
            };
            ok = engine_->drawRadialGlow(glowBounds, glow) && ok;
        }

        // Dense widget grids stay cheap: border + selected halo provide
        // hierarchy; reserve multi-layer shadows for elevated windows.
        ok = materialSurface(bounds, fill, edge, SurfaceMaterial::Glass,
                             design_.layout.cardRadius, false, opacity) && ok;

        accent.a = scaleAlpha(accent.a, focused ? 232 : 112);
        const int railHeight = std::min(bounds.h - 2 * tokens_.spaceMd,
                                        focused ? 56 : 36);
        if (railHeight >= 14 && bounds.w >= 16) {
            const int railY = bounds.y + (bounds.h - railHeight) / 2;
            ok = fillRounded(bounds.x + 9, railY, 3, railHeight,
                             tokens_.radiusXs, accent) && ok;
        }
        return ok;
    }

    bool widgetDivider(int x, int y, int width, SDL_Color color,
                       int opacity = 255) {
        color.a = scaleAlpha(color.a, opacity);
        return width > 0 && fillRect(x, y, width, 1, color);
    }

    // Common outer shells for modal panels and confirmation dialogs. Content
    // layout remains with each surface; these methods standardize elevation,
    // radius and border behavior without touching focus or input ownership.
    bool modalSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                      int opacity = 255) {
        if (!valid(bounds)) return false;
        return materialSurface(bounds, fill, edge, SurfaceMaterial::ElevatedGlass,
                               design_.layout.modalRadius, true, opacity);
    }

    bool dialogSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                       int opacity = 255) {
        if (!valid(bounds)) return false;
        return materialSurface(bounds, fill, edge, SurfaceMaterial::ElevatedGlass,
                               design_.layout.modalRadius, true, opacity);
    }

    bool sidePanelSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                          int opacity = 255) {
        if (!valid(bounds)) return false;
        return materialSurface(bounds, fill, edge, SurfaceMaterial::ElevatedGlass,
                               design_.layout.panelRadius, true, opacity);
    }

    bool button(const SDL_Rect& bounds, ButtonVariant variant,
                ButtonState state, SDL_Color fill, SDL_Color edge,
                int radius = 10, SDL_Color accent = SDL_Color{0,0,0,0}) {
        if (!valid(bounds)) return false;
        const ButtonPaintRules paint = resolveButtonPaint(variant, state);
        fill = withScaledAlpha(fill, paint.alphaScale);
        edge = withScaledAlpha(edge, paint.alphaScale);
        accent = accent.a == 0 ? toSdlColor(tokens_.accent) : accent;
        accent = withScaledAlpha(accent, paint.alphaScale);
        radius = clampToken(radius, 0,
            design_.classicChrome ? 0 : design_.layout.buttonRadius);
        bool ok = true;
        const bool glassButton =
            (variant == ButtonVariant::Glass || variant == ButtonVariant::Chip) &&
            design_.glassSurfaces && tokens_.glassMaterials;

        if (paint.drawFill) {
            if (glassButton) {
                ok = materialSurface(bounds, fill, edge, SurfaceMaterial::Glass,
                                     radius, false, 255) && ok;
            } else {
                ok = fillRounded(bounds.x, bounds.y, bounds.w, bounds.h, radius, fill) && ok;
            }
        }
        // Glass surfaces already own their outer and inner strokes.
        if (paint.drawEdge && !glassButton)
            ok = outlineRounded(bounds.x, bounds.y, bounds.w, bounds.h, radius, edge) && ok;
        if (paint.drawAccentRail) {
            const int railHeight = variant == ButtonVariant::Rail ? 3 : 2;
            const int inset = variant == ButtonVariant::Minimal
                ? std::min(18, std::max(0, (bounds.w - 4) / 2)) : 0;
            ok = fillRect(bounds.x + inset, bounds.y + bounds.h - railHeight,
                          std::max(1, bounds.w - inset * 2), railHeight, accent) && ok;
        }
        if (paint.drawFocusRing) {
            SDL_Color focus = withScaledAlpha(toSdlColor(tokens_.focus), paint.alphaScale);
            const int ring = tokens_.focusRingWidth;
            for (int layer = 0; layer < ring; ++layer) {
                ok = outlineRounded(bounds.x - 2 - layer, bounds.y - 2 - layer,
                    bounds.w + 4 + layer * 2, bounds.h + 4 + layer * 2,
                    radius + 2 + layer, focus) && ok;
            }
        }
        return ok;
    }

    bool progressBar(const SDL_Rect& bounds, float progress,
                     SDL_Color track, SDL_Color value,
                     int radius = 6) {
        if (!valid(bounds)) return false;
        const float bounded = std::isfinite(progress)
            ? std::max(0.0f, std::min(1.0f, progress)) : 0.0f;
        bool ok = fillRounded(bounds.x, bounds.y, bounds.w, bounds.h, radius, track);
        const int width = static_cast<int>(
            static_cast<float>(bounds.w) * bounded + 0.5f);
        if (width > 0) {
            ok = fillRounded(bounds.x, bounds.y, width, bounds.h,
                             std::min(radius, width / 2), value) && ok;
        }
        return ok;
    }

    bool divider(int x, int y, int width, SDL_Color color) {
        return width > 0 && fillRect(x, y, width, 1, color);
    }

private:
    static SDL_Color toSdlColor(ColorToken color) noexcept {
        return SDL_Color{color.r, color.g, color.b, color.a};
    }

    static bool valid(const SDL_Rect& bounds) noexcept {
        return bounds.w > 0 && bounds.h > 0;
    }

    static Uint8 scaleAlpha(Uint8 alpha, int scale) noexcept {
        return static_cast<Uint8>(
            (static_cast<unsigned int>(alpha) *
             static_cast<unsigned int>(clampToken(scale, 0, 255))) / 255u);
    }

    static SDL_Color withScaledAlpha(SDL_Color color, std::uint8_t scale) noexcept {
        color.a = scaleAlpha(color.a, scale);
        return color;
    }

    int boundedRadius(int radius) const noexcept {
        return clampToken(radius, 0,
            design_.classicChrome ? 0 : design_.layout.modalRadius);
    }

    bool fillRect(int x, int y, int width, int height, SDL_Color color) {
        if (!renderer_ || width <= 0 || height <= 0) return false;
        if (engine_ && engine_->ready() &&
            engine_->fillRect(x, y, width, height, color)) return true;
        if (SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a) != 0)
            return false;
        const SDL_Rect rect{x, y, width, height};
        return SDL_RenderFillRect(renderer_, &rect) == 0;
    }

    bool fillRounded(int x, int y, int width, int height,
                     int radius, SDL_Color color) {
        if (!renderer_ || width <= 0 || height <= 0) return false;
        const int safeRadius = boundedRadius(radius);
        if (engine_ && engine_->ready() &&
            engine_->fillRoundedRect(x, y, width, height, safeRadius, color)) return true;

        const int corner = std::max(0, std::min(
            safeRadius, std::min(width / 2, height / 2)));
        if (SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a) != 0)
            return false;
        if (corner == 0) {
            const SDL_Rect rect{x, y, width, height};
            return SDL_RenderFillRect(renderer_, &rect) == 0;
        }
        bool ok = true;
        if (height > 2 * corner) {
            const SDL_Rect middle{x, y + corner, width, height - 2 * corner};
            ok = SDL_RenderFillRect(renderer_, &middle) == 0 && ok;
        }
        for (int row = 0; row < corner; ++row) {
            const double dy = static_cast<double>(corner - row);
            const int inset = static_cast<int>(std::ceil(
                static_cast<double>(corner) - std::sqrt(std::max(
                    0.0, static_cast<double>(corner * corner) - dy * dy))));
            ok = SDL_RenderDrawLine(renderer_, x + inset, y + row,
                x + width - inset - 1, y + row) == 0 && ok;
            ok = SDL_RenderDrawLine(renderer_, x + inset, y + height - 1 - row,
                x + width - inset - 1, y + height - 1 - row) == 0 && ok;
        }
        return ok;
    }

    bool outlineRounded(int x, int y, int width, int height,
                        int radius, SDL_Color color) {
        if (!renderer_ || width <= 0 || height <= 0) return false;
        const int safeRadius = boundedRadius(radius);
        if (engine_ && engine_->ready() &&
            engine_->drawRoundedOutline(x, y, width, height, safeRadius, color)) return true;

        const int corner = std::max(0, std::min(
            safeRadius, std::min(width / 2, height / 2)));
        if (SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a) != 0)
            return false;
        if (corner == 0) {
            const SDL_Rect rect{x, y, width, height};
            return SDL_RenderDrawRect(renderer_, &rect) == 0;
        }
        bool ok = true;
        if (width > 2 * corner) {
            ok = SDL_RenderDrawLine(renderer_, x + corner, y,
                x + width - corner - 1, y) == 0 && ok;
            ok = SDL_RenderDrawLine(renderer_, x + corner, y + height - 1,
                x + width - corner - 1, y + height - 1) == 0 && ok;
        }
        if (height > 2 * corner) {
            ok = SDL_RenderDrawLine(renderer_, x, y + corner,
                x, y + height - corner - 1) == 0 && ok;
            ok = SDL_RenderDrawLine(renderer_, x + width - 1, y + corner,
                x + width - 1, y + height - corner - 1) == 0 && ok;
        }
        for (int row = 0; row < corner; ++row) {
            const double dy = static_cast<double>(corner - row);
            const int inset = static_cast<int>(std::ceil(
                static_cast<double>(corner) - std::sqrt(std::max(
                    0.0, static_cast<double>(corner * corner) - dy * dy))));
            ok = SDL_RenderDrawPoint(renderer_, x + inset, y + row) == 0 && ok;
            ok = SDL_RenderDrawPoint(renderer_, x + width - 1 - inset, y + row) == 0 && ok;
            ok = SDL_RenderDrawPoint(renderer_, x + inset, y + height - 1 - row) == 0 && ok;
            ok = SDL_RenderDrawPoint(renderer_, x + width - 1 - inset,
                y + height - 1 - row) == 0 && ok;
        }
        return ok;
    }

    desknx::visual::VisualEngine* engine_{nullptr};
    SDL_Renderer* renderer_{nullptr};
    ThemeTokens tokens_{};
    DesignSystem design_{};
};

} // namespace desknx::ui
