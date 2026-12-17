#pragma once

#include <SDL2/SDL.h>
#include <desknx/UiComponentRules.hpp>
#include <desknx/ThemeModule.hpp>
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

    void setThemeModule(const ThemeModule& module, ColorToken accent) noexcept {
        theme_ = &module;
        design_ = normalizeDesignSystem(module.createDesignSystem
            ? module.createDesignSystem(accent) : CreateDesignSystem(0, accent));
        tokens_ = design_.colors;
    }

    void setDesignSystem(const DesignSystem& system) noexcept {
        theme_ = nullptr;
        design_ = normalizeDesignSystem(system);
        tokens_ = design_.colors;
    }

    const DesignSystem& designSystem() const noexcept { return design_; }

    // Compatibility adapter for older call sites. New code should provide the
    // complete semantic system once per frame instead of piecemeal colors.
    void setThemeTokens(const ThemeTokens& tokens) noexcept {
        theme_ = nullptr;
        tokens_ = normalizeThemeTokens(tokens);
        design_.colors = tokens_;
        design_.glassSurfaces = tokens_.glassMaterials;
        design_.classicChrome = !tokens_.glassMaterials;
    }

    const ThemeTokens& themeTokens() const noexcept { return tokens_; }

    ColorToken applyThemeColor(ThemeColorRole role, ColorToken source) const noexcept {
        return theme_ && theme_->colorTreatment
            ? theme_->colorTreatment(role, source) : source;
    }

    TypographyStyle typography(TextRole role) const noexcept {
        return theme_ && theme_->typography
            ? theme_->typography(role) : TypographyFor(role);
    }

    ThemeComponentStyle componentStyle(ThemeComponentRole role,
                                       bool active=false,bool focused=false) const noexcept {
        return styleFor(role,active,focused);
    }

    ThemeChromeStyle chromeStyle(ThemeChromeRole role,int variant=0,
                                 bool active=false) const noexcept {
        return theme_ && theme_->chromeStyle
            ? theme_->chromeStyle(role,variant,active,tokens_.accent)
            : ThemeChromeStyle{};
    }

    // Shared primitive used by the legacy screen composition while it is
    // migrated. Theme modules classify the semantic color/size; this class
    // owns the SDL drawing and preserves the existing low-cost renderer path.
    bool roundedRect(const SDL_Rect& bounds, int radius, SDL_Color fill,
                     int fallbackRadiusLimit = 10) {
        if (!valid(bounds)) return false;
        const ColorToken color{fill};
        if (theme_ && theme_->shouldUseBeveledSurface &&
            theme_->shouldUseBeveledSurface(color, bounds.w, bounds.h)) {
            return classicSurface(bounds, toSdlColor(tokens_.surface), true);
        }
        const int radiusLimit = engine_ && engine_->ready()
            ? std::min(bounds.w / 2, bounds.h / 2)
            : clampToken(fallbackRadiusLimit, 0,
                         std::min(bounds.w / 2, bounds.h / 2));
        return fillRoundedWithRadius(bounds.x, bounds.y, bounds.w, bounds.h,
                                     clampToken(radius, 0, radiusLimit), fill);
    }

    bool beveledSurface(const SDL_Rect& bounds, bool sunken, SDL_Color face) {
        return classicSurface(bounds, face, sunken);
    }

    bool surface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                 int radius, bool shadow = true, int opacity = 255) {
        const ThemeComponentStyle style = styleFor(
            ThemeComponentRole::Panel, false, false);
        return materialSurface(bounds, fill, edge, style.material,
            style.radius >= 0 ? style.radius : radius,
            style.bevel ? false : (style.shadow && shadow), opacity);
    }

    // One painting contract for all translucent panels. Glass is a tinted,
    // layered SDL material with a cached highlight ramp; it intentionally does
    // not sample/blur the framebuffer. That expensive effect remains a separate
    // hardware-validated renderer capability, not a per-frame readback.
    bool materialSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                         SurfaceMaterial material, int radius,
                         bool shadow = true, int opacity = 255) {
        if (!valid(bounds)) return false;

        if (design_.classicChrome) {
            const ColorToken& face = material == SurfaceMaterial::ElevatedGlass
                ? tokens_.surfaceElevated
                : material == SurfaceMaterial::Inset ? tokens_.surfaceInset
                                                     : tokens_.surface;
            return classicSurface(bounds, toSdlColor(face),
                                  material == SurfaceMaterial::Inset);
        }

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

    // Generic renderer for module-owned semantic chrome. The module supplies
    // style data only; SDL ownership and rendering stay in this shared class.
    bool chromeSurface(const SDL_Rect& bounds,const ThemeChromeStyle& style,
                       int opacity=255) {
        if(!valid(bounds)||!style.drawSurface)return false;
        const SDL_Color fill{style.fill.r,style.fill.g,style.fill.b,style.fill.a};
        const SDL_Color edge{style.edge.r,style.edge.g,style.edge.b,style.edge.a};
        if(style.bevel)return classicSurface(bounds,fill,style.sunken);

        // Classic themes use flat semantic chrome for title bars and section
        // headers. Do not route these through materialSurface(): its classic
        // compatibility path substitutes the global panel face, erasing
        // module-provided role colors such as the Windows title navy.
        if (design_.classicChrome) {
            fill.a = scaleAlpha(fill.a, clampToken(opacity, 0, 255));
            edge.a = scaleAlpha(edge.a, clampToken(opacity, 0, 255));
            bool ok = fillRect(bounds.x, bounds.y, bounds.w, bounds.h, fill);
            if (edge.a > 0) {
                ok = outlineRounded(bounds.x, bounds.y, bounds.w, bounds.h,
                                    0, edge) && ok;
            }
            return ok;
        }

        return materialSurface(bounds,fill,edge,style.material,
                               style.radius,true,opacity);
    }

    // Draws a theme-owned accent rule using semantic placement metadata.
    // Offset -1 means inside the bottom edge; -2 means just outside the bottom;
    // non-negative values are offsets from the top of the supplied visual bounds.
    bool chromeAccentLine(const SDL_Rect& bounds,const ThemeChromeStyle& style) {
        if(!valid(bounds)||!style.accentLine||style.accentLineHeight<=0)return false;
        const int inset=clampToken(style.accentLineInset,0,std::max(0,(bounds.w-1)/2));
        const int width=bounds.w-inset*2;
        if(width<=0)return false;
        int y=bounds.y;
        switch(style.accentLinePlacement) {
        case ThemeAccentLinePlacement::Top: break;
        case ThemeAccentLinePlacement::Bottom: y+=bounds.h-style.accentLineHeight; break;
        case ThemeAccentLinePlacement::OutsideBottom: y+=bounds.h+1; break;
        case ThemeAccentLinePlacement::Offset: y+=style.accentLineOffsetY; break;
        }
        const SDL_Color accent{style.accent.r,style.accent.g,style.accent.b,style.accent.a};
        return fillRect(bounds.x+inset,y,width,style.accentLineHeight,accent);
    }

    // Shared widget shell. Theme modules decide visual grammar; the core
    // retains identical layout, focus ownership, input and data rendering.
    bool widgetSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                       SDL_Color accent, bool focused, int opacity = 255) {
        if (!valid(bounds)) return false;
        const ThemeComponentStyle style = styleFor(
            ThemeComponentRole::Widget, false, focused);
        if (style.bevel) {
            return classicSurface(bounds, toSdlColor(tokens_.surface), style.sunken);
        }
        bool ok = true;
        if (style.focusGlow && focused && engine_ && engine_->ready()) {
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
        ok = materialSurface(bounds, fill, edge, style.material,
                             style.radius, style.shadow, opacity) && ok;
        if (style.accentRail) {
            accent.a = scaleAlpha(accent.a, focused ? 232 : 112);
            const int railHeight = std::min(bounds.h - 2 * tokens_.spaceMd,
                                            focused ? 56 : 36);
            if (railHeight >= 14 && bounds.w >= 16) {
                const int railY = bounds.y + (bounds.h - railHeight) / 2;
                ok = fillRounded(bounds.x + 9, railY, 3, railHeight,
                                 tokens_.radiusXs, accent) && ok;
            }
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
        const ThemeComponentStyle style = styleFor(
            ThemeComponentRole::Modal, false, false);
        return materialSurface(bounds, fill, edge, style.material,
                               style.radius, style.shadow, opacity);
    }

    bool dialogSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                       int opacity = 255) {
        return modalSurface(bounds, fill, edge, opacity);
    }

    bool sidePanelSurface(const SDL_Rect& bounds, SDL_Color fill, SDL_Color edge,
                          int opacity = 255) {
        if (!valid(bounds)) return false;
        const ThemeComponentStyle style = styleFor(
            ThemeComponentRole::SidePanel, false, false);
        return materialSurface(bounds, fill, edge, style.material,
                               style.radius, style.shadow, opacity);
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
        const ThemeComponentRole role = variant == ButtonVariant::Chip
            ? ThemeComponentRole::Chip : ThemeComponentRole::Button;
        const ThemeComponentStyle style = styleFor(role, state.active, state.focused);
        if (!state.active && !state.focused && style.idleEdge.a > 0) {
            edge = toSdlColor(style.idleEdge);
        }

        if (style.bevel) {
            bool ok = true;
            if (paint.drawFill) {
                ok = classicSurface(bounds, toSdlColor(tokens_.surface),
                                    style.sunken) && ok;
            }
            if (state.focused && bounds.w > 8 && bounds.h > 8)
                ok = outlineRounded(bounds.x + 4, bounds.y + 4,
                    bounds.w - 8, bounds.h - 8, 0,
                    SDL_Color{0,0,0,255}) && ok;
            return ok;
        }

        radius = clampToken(style.radius >= 0 ? style.radius : radius, 0,
                            design_.layout.buttonRadius);
        bool ok = true;
        const bool glassButton =
            (style.material == SurfaceMaterial::Glass ||
             style.material == SurfaceMaterial::ElevatedGlass) &&
            design_.glassSurfaces && tokens_.glassMaterials;
        if (paint.drawFill) {
            if (glassButton)
                ok = materialSurface(bounds, fill, edge, style.material,
                                     radius, style.shadow, 255) && ok;
            else
                ok = fillRounded(bounds.x, bounds.y, bounds.w, bounds.h,
                                 radius, fill) && ok;
        }
        if (paint.drawEdge && !glassButton)
            ok = outlineRounded(bounds.x, bounds.y, bounds.w, bounds.h,
                                radius, edge) && ok;
        if (paint.drawAccentRail &&
            (style.accentRail || variant == ButtonVariant::Rail ||
             variant == ButtonVariant::Minimal)) {
            const int railHeight = variant == ButtonVariant::Rail ? 3 : 2;
            const int inset = variant == ButtonVariant::Minimal
                ? std::min(18, std::max(0, (bounds.w - 4) / 2)) : 0;
            ok = fillRect(bounds.x + inset, bounds.y + bounds.h - railHeight,
                          std::max(1, bounds.w - inset * 2), railHeight, accent) && ok;
        }
        if (paint.drawFocusRing) {
            SDL_Color focus = withScaledAlpha(toSdlColor(tokens_.focus), paint.alphaScale);
            const int ring = tokens_.focusRingWidth;
            for (int layer = 0; layer < ring; ++layer)
                ok = outlineRounded(bounds.x - 2 - layer, bounds.y - 2 - layer,
                    bounds.w + 4 + layer * 2, bounds.h + 4 + layer * 2,
                    radius + 2 + layer, focus) && ok;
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
    ThemeComponentStyle styleFor(ThemeComponentRole role, bool active,
                                 bool focused) const noexcept {
        if (theme_ && theme_->componentStyle)
            return theme_->componentStyle(role, active, focused);
        ThemeComponentStyle style{};
        style.radius = design_.layout.cardRadius;
        style.material = SurfaceMaterial::Glass;
        if (design_.classicChrome) {
            style.material = SurfaceMaterial::Solid;
            style.radius = 0;
            style.bevel = true;
            style.sunken = active &&
                (role == ThemeComponentRole::Button || role == ThemeComponentRole::Chip);
            return style;
        }
        switch (role) {
            case ThemeComponentRole::Modal:
                style.material = SurfaceMaterial::ElevatedGlass;
                style.radius = design_.layout.modalRadius;
                style.shadow = true;
                break;
            case ThemeComponentRole::SidePanel:
                style.material = SurfaceMaterial::ElevatedGlass;
                style.radius = design_.layout.panelRadius;
                style.shadow = true;
                break;
            case ThemeComponentRole::Button:
            case ThemeComponentRole::Chip:
                style.radius = design_.layout.buttonRadius;
                style.sunken = active;
                break;
            case ThemeComponentRole::Widget:
                style.accentRail = true;
                style.focusGlow = focused;
                break;
            case ThemeComponentRole::Panel:
            case ThemeComponentRole::Tile:
            case ThemeComponentRole::Dock:
                break;
        }
        return style;
    }

    bool classicSurface(const SDL_Rect& bounds, SDL_Color face, bool sunken) {
        if (!renderer_ || !valid(bounds)) return false;
        face.a = 255;
        bool ok = fillRect(bounds.x, bounds.y, bounds.w, bounds.h, face);
        const SDL_Color outerTop = sunken
            ? SDL_Color{128,128,128,255} : SDL_Color{255,255,255,255};
        const SDL_Color innerTop = sunken
            ? SDL_Color{64,64,64,255} : SDL_Color{223,223,223,255};
        const SDL_Color outerBottom = sunken
            ? SDL_Color{255,255,255,255} : SDL_Color{128,128,128,255};
        const SDL_Color innerBottom = sunken
            ? SDL_Color{223,223,223,255} : SDL_Color{64,64,64,255};
        const auto batch = [this,&ok](const SDL_Rect* items,std::size_t count,
                                      SDL_Color color) {
            if (count == 0) return;
            if (engine_ && engine_->ready() &&
                engine_->fillRects(items,count,color)) return;
            for (std::size_t i=0;i<count;++i)
                ok = fillRect(items[i].x,items[i].y,items[i].w,items[i].h,color) && ok;
        };
        const SDL_Rect outerTopRects[] = {
            {bounds.x,bounds.y,bounds.w,1},{bounds.x,bounds.y,1,bounds.h}
        };
        const SDL_Rect outerBottomRects[] = {
            {bounds.x+bounds.w-1,bounds.y,1,bounds.h},
            {bounds.x,bounds.y+bounds.h-1,bounds.w,1}
        };
        batch(outerTopRects,2,outerTop);
        batch(outerBottomRects,2,outerBottom);
        if (bounds.w > 3 && bounds.h > 3) {
            const SDL_Rect innerTopRects[] = {
                {bounds.x+1,bounds.y+1,bounds.w-2,1},
                {bounds.x+1,bounds.y+1,1,bounds.h-2}
            };
            const SDL_Rect innerBottomRects[] = {
                {bounds.x+bounds.w-2,bounds.y+1,1,bounds.h-2},
                {bounds.x+1,bounds.y+bounds.h-2,bounds.w-2,1}
            };
            batch(innerTopRects,2,innerTop);
            batch(innerBottomRects,2,innerBottom);
        }
        return ok;
    }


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
        return fillRoundedWithRadius(x,y,width,height,boundedRadius(radius),color);
    }

    bool fillRoundedWithRadius(int x,int y,int width,int height,
                               int safeRadius,SDL_Color color) {
        if (!renderer_ || width <= 0 || height <= 0) return false;
        safeRadius = clampToken(safeRadius,0,std::min(width/2,height/2));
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
    const ThemeModule* theme_{nullptr};
};

} // namespace desknx::ui
