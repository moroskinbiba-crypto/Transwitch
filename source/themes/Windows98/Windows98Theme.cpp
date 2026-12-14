#include <desknx/ThemeModule.hpp>
#include <algorithm>
namespace desknx::ui { namespace {
DesignSystem makeDesign(ColorToken accent) noexcept {
 DesignSystem s{}; auto& c=s.colors;
  c.accent=accent.a==0?ColorToken{0,0,128,255}:accent;
  c.canvas={0,128,128,255};c.canvasGradientStart={0,0,128,255};
  c.canvasGradientEnd={0,0,128,255};
  s.glassSurfaces=false; s.classicChrome=true;
 c.focus={0,0,0,255}; c.edge={255,255,255,255}; c.cornerRadius=0;
 c.surface={192,192,192,255}; c.surfaceElevated={223,223,223,255}; c.surfaceInset={128,128,128,255}; c.divider={128,128,128,255};
 c.textPrimary={0,0,0,255}; c.textSecondary={64,64,64,255}; c.textTertiary={96,96,96,255};
 c.success={0,128,0,255}; c.warning={128,96,0,255}; c.danger={128,0,0,255}; c.shadow={0,0,0,0}; c.scrim={0,0,0,128};
 c.surfaceHighlightStart={255,255,255,0}; c.surfaceHighlightEnd={255,255,255,0}; c.surfaceInnerEdge={255,255,255,0}; c.glassMaterials=false;
 c.radiusXs=0;c.radiusSm=0;c.radiusLg=0;c.radiusXl=0;c.spaceXs=4;c.spaceSm=8;c.spaceMd=12;c.spaceLg=16;c.spaceXl=24;
 c.minimumTouchTarget=44;c.iconSm=16;c.iconMd=24;c.iconLg=32;c.focusRingWidth=2;c.glowOpacity=0;
 s.layout.cardRadius=0;s.layout.panelRadius=0;s.layout.modalRadius=0;s.layout.buttonRadius=0;
 return normalizeDesignSystem(s);
}
ThemeVisualPolicy policy() noexcept { return {true,false,false,false,false,true,true,0,0}; }
ThemeComponentStyle component(ThemeComponentRole role,bool active,bool focused) noexcept {
 ThemeComponentStyle s{}; s.material=SurfaceMaterial::Solid;s.radius=0;s.bevel=true;
 if(role==ThemeComponentRole::Button||role==ThemeComponentRole::Chip)s.sunken=active;
 else if(role==ThemeComponentRole::Widget)s.sunken=focused;
 return s;
}
ColorToken colorTreatment(ThemeColorRole,ColorToken source) noexcept { return source; }
bool shouldUseBeveledSurface(ColorToken fill,int width,int height) noexcept {
 if(width<24||height<16||fill.a<160)return false;
 const int maximum=std::max({static_cast<int>(fill.r),static_cast<int>(fill.g),
                             static_cast<int>(fill.b)});
 const int minimum=std::min({static_cast<int>(fill.r),static_cast<int>(fill.g),
                             static_cast<int>(fill.b)});
 const int luminance=(static_cast<int>(fill.r)*3+
     static_cast<int>(fill.g)*6+static_cast<int>(fill.b))/10;
 const bool redDominant=static_cast<int>(fill.r)*4>static_cast<int>(fill.g)*5&&
     static_cast<int>(fill.r)*4>static_cast<int>(fill.b)*5;
 const bool greenDominant=static_cast<int>(fill.g)*4>static_cast<int>(fill.r)*5&&
     static_cast<int>(fill.g)*4>static_cast<int>(fill.b)*5;
 const bool blueDominant=static_cast<int>(fill.b)*4>static_cast<int>(fill.r)*5&&
     static_cast<int>(fill.b)*4>static_cast<int>(fill.g)*5;
 const bool saturatedAccent=(maximum-minimum>=35)&&
     (redDominant||greenDominant||blueDominant);
 return luminance<112&&!saturatedAccent;
}
ThemeChromeStyle chrome(ThemeChromeRole role,int,bool active,ColorToken accent) noexcept {
 ThemeChromeStyle s{};s.accent=accent;s.material=SurfaceMaterial::Solid;
 s.fill={192,192,192,255};s.edge={128,128,128,255};
 s.primaryText={0,0,0,255};s.secondaryText={64,64,64,255};
 switch(role){
 case ThemeChromeRole::HeaderBand:
  s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::HeaderBrand:
  break;
 case ThemeChromeRole::HeaderTool:
  s.drawSurface=true;s.bevel=true;s.sunken=active;
  s.primaryText={0,0,0,255};s.icon={64,64,64,255};break;
 case ThemeChromeRole::HeaderProfile:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.drawSurface=true;s.bevel=true;s.icon={64,64,64,255};break;
 case ThemeChromeRole::WorkspaceFrame:
  s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::WorkspaceTitlebar:
  s.fill={0,0,128,255};s.primaryText={255,255,255,255};s.drawSurface=true;break;
 case ThemeChromeRole::WorkspaceGrid:
  break;
 case ThemeChromeRole::WorkspaceFooter:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.primaryText={0,0,0,255};s.secondaryText={64,64,64,255};
  s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::EmptyCell:
  s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::WidgetSurface:
  s.fill={22,29,42,255};s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::LibrarySurface:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::LibraryHeader:
  s.fill={192,192,192,255};s.primaryText={0,0,0,255};
  s.secondaryText={64,64,64,255};break;
 case ThemeChromeRole::LibraryToolbarChip:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.primaryText={0,0,0,255};s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::LibraryListSurface:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::LibraryDetailSurface:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::SettingsCategory:
  s.fill=active?ColorToken{0,0,128,255}:ColorToken{192,192,192,255};
  s.edge=active?ColorToken{255,255,255,255}:ColorToken{128,128,128,255};
  s.drawSurface=true;s.bevel=true;s.sunken=active;
  s.primaryText=active?ColorToken{255,255,255,255}:ColorToken{0,0,0,255};
  s.secondaryText=active?ColorToken{223,223,223,255}:ColorToken{64,64,64,255};
  s.icon=s.primaryText;s.accent={0,0,128,255};break;
 case ThemeChromeRole::SettingsRow:
  s.fill=active?ColorToken{0,0,128,255}:ColorToken{192,192,192,255};
  s.edge=active?ColorToken{255,255,255,255}:ColorToken{128,128,128,255};
  s.drawSurface=true;s.bevel=true;s.sunken=active;
  s.primaryText=active?ColorToken{255,255,255,255}:ColorToken{0,0,0,255};
  s.secondaryText=active?ColorToken{223,223,223,255}:ColorToken{64,64,64,255};
  s.accent={0,0,128,255};break;
 case ThemeChromeRole::SettingsBackButton:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.drawSurface=true;s.bevel=true;s.primaryText={0,0,0,255};break;
 case ThemeChromeRole::ToolsMenuCard:
  s.fill=active?ColorToken{0,0,128,255}:ColorToken{192,192,192,255};
  s.edge=active?ColorToken{255,255,255,255}:ColorToken{128,128,128,255};
  s.drawSurface=true;s.bevel=true;s.sunken=active;
  s.primaryText=active?ColorToken{255,255,255,255}:ColorToken{0,0,0,255};
  s.secondaryText={64,64,64,255};s.accent=accent;break;
 case ThemeChromeRole::ToolsMenuIconBadge:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.drawSurface=true;s.bevel=true;s.icon={0,0,128,255};break;
 case ThemeChromeRole::ToolsMenuBackButton:
  s.fill={192,192,192,255};s.edge={128,128,128,255};
  s.drawSurface=true;s.bevel=true;s.primaryText={0,0,0,255};break;
 case ThemeChromeRole::LauncherBackdrop:
  s.fullBleed=true;break;
 case ThemeChromeRole::DockBackdrop:
  s.fill={192,192,192,255};s.fullBleed=true;s.drawSurface=true;break;
 case ThemeChromeRole::DockSurface:
  s.fill={192,192,192,255};s.drawSurface=true;s.bevel=true;break;
 case ThemeChromeRole::DockTab:
  s.drawSurface=true;s.bevel=true;s.sunken=active;s.primaryText=active
    ?ColorToken{0,0,0,255}:ColorToken{64,64,64,255};break;
 }
 return s;
}
TypographyStyle typography(TextRole role) noexcept { return TypographyFor(role); }
const ThemeModule module{ThemeId::Windows98,"windows98","Windows 98",&makeDesign,&policy,&component,&colorTreatment,&shouldUseBeveledSurface,&chrome,&typography};
} const ThemeModule& Windows98ThemeModule() noexcept { return module; }
} // namespace desknx::ui
