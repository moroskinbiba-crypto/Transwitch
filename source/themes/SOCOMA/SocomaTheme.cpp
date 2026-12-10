#include <desknx/ThemeModule.hpp>
namespace desknx::ui { namespace {
DesignSystem makeDesign(ColorToken accent) noexcept {
 DesignSystem s{}; auto& c=s.colors;c.accent=accent;s.glassSurfaces=true;s.classicChrome=false;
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
 case ThemeComponentRole::Button:case ThemeComponentRole::Chip:s.radius=8;s.sunken=active;break;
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
const ThemeModule module{ThemeId::SOCOMA,"socoma","SOCOMA",&makeDesign,&policy,&component,&colorTreatment,&shouldUseBeveledSurface};
} const ThemeModule& SocomaThemeModule() noexcept { return module; }
} // namespace desknx::ui
