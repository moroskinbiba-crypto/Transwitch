#include <desknx/ThemeModule.hpp>
namespace desknx::ui { namespace {
DesignSystem makeDesign(ColorToken accent) noexcept {
 DesignSystem s{}; auto& c=s.colors;
  c.accent=accent.a==0?ColorToken{91,177,210,255}:accent;
  c.canvas={8,15,22,255};c.canvasGradientStart={9,19,28,255};
  c.canvasGradientEnd={8,15,22,255};
  s.glassSurfaces=true;s.classicChrome=false;
 c.focus={236,248,255,236};c.edge={157,207,228,82};c.cornerRadius=14;c.surface={12,27,40,164};
 c.surfaceElevated={16,36,52,198};c.surfaceInset={5,17,27,126};c.divider={176,216,232,48};
 c.textPrimary={244,249,252,255};c.textSecondary={185,204,216,255};c.textTertiary={132,157,174,255};
 c.success={108,214,169,255};c.warning={245,190,108,255};c.danger={242,116,124,255};c.shadow={0,0,0,92};c.scrim={2,8,14,176};
 c.surfaceHighlightStart={255,255,255,38};c.surfaceHighlightEnd={255,255,255,0};c.surfaceInnerEdge={225,245,255,24};c.glassMaterials=true;
 c.radiusXs=4;c.radiusSm=8;c.radiusLg=14;c.radiusXl=20;c.spaceXs=4;c.spaceSm=8;c.spaceMd=12;c.spaceLg=20;c.spaceXl=28;
 c.minimumTouchTarget=44;c.iconSm=16;c.iconMd=24;c.iconLg=32;c.focusRingWidth=2;c.glowOpacity=38;
 s.layout.cardRadius=14;s.layout.panelRadius=16;s.layout.modalRadius=18;s.layout.buttonRadius=8;
 return normalizeDesignSystem(s);
}
ThemeVisualPolicy policy() noexcept { return {false,true,false,true,true,false,false,8,18}; }
ThemeComponentStyle component(ThemeComponentRole role,bool active,bool focused) noexcept {
 ThemeComponentStyle s{};s.material=SurfaceMaterial::Glass;s.radius=14;
 switch(role){
 case ThemeComponentRole::Panel:s.radius=14;s.shadow=true;break;
 case ThemeComponentRole::Modal:s.material=SurfaceMaterial::ElevatedGlass;s.radius=18;s.shadow=true;break;
 case ThemeComponentRole::SidePanel:s.material=SurfaceMaterial::ElevatedGlass;s.radius=16;s.shadow=true;break;
 case ThemeComponentRole::Button:case ThemeComponentRole::Chip:
  s.radius=8;s.sunken=active;s.idleEdge={145,194,214,78};break;
 case ThemeComponentRole::Widget:s.accentRail=true;s.focusGlow=focused;break;
 case ThemeComponentRole::Tile:s.focusGlow=focused;break;
 case ThemeComponentRole::Dock:s.radius=8;break;
 } return s;
}
ColorToken colorTreatment(ThemeColorRole role,ColorToken source) noexcept {
 ColorToken target{};
 unsigned amount=0;
 switch(role){
 case ThemeColorRole::SurfaceFill:target={17,37,52,255};amount=22u;break;
 case ThemeColorRole::SurfaceEdge:target={116,166,194,255};amount=42u;break;
 default:return source;
 }
 const auto mix=[amount](std::uint8_t from,std::uint8_t to) noexcept {
  return static_cast<std::uint8_t>((static_cast<unsigned>(from)*(255u-amount)+
   static_cast<unsigned>(to)*amount+127u)/255u);
 };
 source.r=mix(source.r,target.r);source.g=mix(source.g,target.g);
 source.b=mix(source.b,target.b);
 return source;
}
bool shouldUseBeveledSurface(ColorToken,int,int) noexcept { return false; }
ThemeChromeStyle chrome(ThemeChromeRole role,int variant,bool active,ColorToken accent) noexcept {
 ThemeChromeStyle s{};s.accent=accent;s.primaryText={244,249,252,255};
 s.secondaryText={185,204,216,255};s.material=SurfaceMaterial::Glass;
 switch(role){
 case ThemeChromeRole::HeaderBand:
  s.fill={8,20,31,164};s.edge={145,204,226,76};s.radius=14;
  s.drawSurface=true;s.accentLine=true;s.accentLineInset=24;
  s.accentLinePlacement=ThemeAccentLinePlacement::Bottom;s.accent.a=118;break;
 case ThemeChromeRole::HeaderBrand:
  s.fill={13,27,38,150};s.edge={128,190,214,92};s.radius=12;
  s.drawSurface=true;s.icon={215,228,246,255};break;
 case ThemeChromeRole::HeaderTool:
  s.radius=variant==1?9:(variant==2?14:13);
  s.primaryText=active?ColorToken{255,255,255,255}:ColorToken{179,191,207,255};
  s.icon=active?ColorToken{255,255,255,255}:ColorToken{204,214,228,255};
  if(variant==0) {
   s.fill=active?ColorToken{35,75,94,255}:ColorToken{37,47,62,230};
   s.edge={120,174,235,150};s.drawSurface=true;
  } else if(active) {
   s.fill=variant==1?ColorToken{17,37,47,180}:ColorToken{17,37,47,130};
   s.edge={0,0,0,0};s.drawSurface=true;s.accentLine=true;
   s.accentLineInset=variant==1?0:18;
   s.accentLinePlacement=ThemeAccentLinePlacement::Offset;
   s.accentLineOffsetY=variant==1?52:48;
   s.visualOffsetY=-2;s.visualHeight=46;
   s.accentLineHeight=1;s.accent.a=255;
  }
  break;
 case ThemeChromeRole::HeaderProfile:
  s.fill={32,43,59,235};s.edge={255,255,255,24};s.radius=12;
  s.drawSurface=true;s.icon={215,228,246,255};break;
 case ThemeChromeRole::WorkspaceFrame:
  s.fill={6,14,21,158};s.edge={88,148,174,88};s.radius=16;
  s.drawSurface=true;s.accentLine=true;s.accentLinePlacement=ThemeAccentLinePlacement::Top;
  s.accent.a=136;break;
 case ThemeChromeRole::WorkspaceTitlebar:
  break;
 case ThemeChromeRole::WorkspaceGrid:
  s.fill={36,61,73,95};s.drawSurface=true;break;
 case ThemeChromeRole::EmptyCell:
  s.fill={34,63,99,100};s.radius=16;s.drawSurface=true;break;
 case ThemeChromeRole::WidgetSurface:
  s.fill={13,29,41,236};s.radius=14;s.drawSurface=true;break;
 case ThemeChromeRole::LibrarySurface:
  s.fill={10,20,30,252};s.edge={89,144,169,110};
  s.radius=18;s.material=SurfaceMaterial::ElevatedGlass;s.drawSurface=true;break;
 case ThemeChromeRole::LibraryHeader:
  s.fill={15,32,46,246};s.edge={100,157,181,68};
  s.radius=14;s.drawSurface=true;s.accent.a=255;break;
 case ThemeChromeRole::LibraryToolbarChip:
  s.fill={22,43,56,255};s.edge={145,194,214,78};
  s.radius=8;s.material=SurfaceMaterial::Glass;s.drawSurface=true;break;
 case ThemeChromeRole::LibraryListSurface:
  s.fill={13,19,29,255};s.edge={255,255,255,20};
  s.radius=14;s.material=SurfaceMaterial::Inset;s.drawSurface=true;break;
 case ThemeChromeRole::LibraryDetailSurface:
  s.fill={22,31,45,255};s.edge={255,255,255,18};
  s.radius=16;s.material=SurfaceMaterial::ElevatedGlass;s.drawSurface=true;break;
 case ThemeChromeRole::SettingsCategory:
  s.fill=active?ColorToken{36,65,101,255}:ColorToken{22,32,46,220};
  s.edge=active?ColorToken{91,157,238,140}:ColorToken{255,255,255,18};
  s.radius=12;s.material=SurfaceMaterial::Glass;s.drawSurface=true;
  s.primaryText=active?ColorToken{255,255,255,255}:ColorToken{179,191,207,255};
  s.secondaryText={151,170,184,255};
  s.icon=active?ColorToken{255,255,255,255}:ColorToken{151,170,184,255};
  s.accent=accent;break;
 case ThemeChromeRole::SettingsRow:
  s.fill=active?ColorToken{35,61,93,255}:ColorToken{23,33,48,190};
  s.edge=active?ColorToken{91,157,238,115}:ColorToken{255,255,255,10};
  s.radius=10;s.material=SurfaceMaterial::Glass;s.drawSurface=true;
  s.primaryText=active?ColorToken{255,255,255,255}:ColorToken{190,204,220,255};
  s.secondaryText={151,170,184,255};s.accent=accent;break;
 case ThemeChromeRole::SettingsBackButton:
  s.fill={48,59,76,255};s.edge={255,255,255,24};
  s.radius=11;s.material=SurfaceMaterial::Glass;s.drawSurface=true;break;
 case ThemeChromeRole::ToolsMenuCard:
  s.fill=active?ColorToken{34,63,98,255}:ColorToken{23,32,46,255};
  s.edge=active?ColorToken{91,157,238,115}:ColorToken{255,255,255,18};
  s.radius=14;s.material=SurfaceMaterial::Glass;s.drawSurface=true;
  s.primaryText={246,248,252,255};s.secondaryText={151,170,184,255};
  s.accent=accent;break;
 case ThemeChromeRole::ToolsMenuIconBadge:
  s.fill=active?ColorToken{54,108,171,255}:ColorToken{38,51,71,255};
  s.edge={255,255,255,18};s.radius=16;s.material=SurfaceMaterial::Glass;
  s.drawSurface=true;s.icon={255,255,255,255};break;
 case ThemeChromeRole::ToolsMenuBackButton:
  s.fill={54,57,66,255};s.edge={255,255,255,18};
  s.radius=10;s.material=SurfaceMaterial::Glass;s.drawSurface=true;break;
 case ThemeChromeRole::LauncherBackdrop:
  s.fullBleed=true;break;
 case ThemeChromeRole::WorkspaceFooter:
  s.fill={10,20,31,190};s.edge={110,170,194,88};
  s.radius=14;s.material=SurfaceMaterial::ElevatedGlass;s.drawSurface=true;
  s.accentLine=true;s.accentLinePlacement=ThemeAccentLinePlacement::Top;
  s.accentLineInset=16;s.accentLineHeight=2;s.accent.a=142;break;
 case ThemeChromeRole::DockBackdrop:
  break;
 case ThemeChromeRole::DockSurface:
  s.fill={10,20,31,168};s.edge={110,170,194,88};s.radius=16;
  s.drawSurface=true;s.accentLine=true;s.accentLinePlacement=ThemeAccentLinePlacement::Top;
  s.accent.a=132;break;
 case ThemeChromeRole::DockTab:
  s.fill=active?ColorToken{42,72,96,178}:ColorToken{16,72,40,86};
  s.edge={116,177,200,static_cast<std::uint8_t>(active?138:64)};
  s.radius=8;s.drawSurface=true;s.accentLine=active;
  s.accent.a=196;s.accentLineInset=12;s.accentLineHeight=1;
  s.accentLinePlacement=ThemeAccentLinePlacement::OutsideBottom;
  s.primaryText=active?ColorToken{255,255,255,255}:ColorToken{145,158,180,255};
  break;
 }
 return s;
}
TypographyStyle typography(TextRole role) noexcept { return TypographyFor(role); }
const ThemeModule module{ThemeId::SOCOMA,"socoma","SOCOMA",&makeDesign,&policy,&component,&colorTreatment,&shouldUseBeveledSurface,&chrome,&typography};
} const ThemeModule& SocomaThemeModule() noexcept { return module; }
} // namespace desknx::ui
