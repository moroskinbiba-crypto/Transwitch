#include <desknx/ThemeModule.hpp>
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){using namespace desknx::ui;
 assert(ThemeRegistry::count()==2);
 const auto& w=ThemeRegistry::at(0);const auto& s=ThemeRegistry::at(1);
 assert(w.id==ThemeId::Windows98&&std::strcmp(w.key,"windows98")==0);
 assert(s.id==ThemeId::SOCOMA&&std::strcmp(s.key,"socoma")==0);
 assert(&ThemeRegistry::fromLegacyIndex(99)==&w);
 assert(&ThemeRegistry::byId(static_cast<ThemeId>(99))==&w);
 assert(ThemeRegistry::legacyIndexFor(ThemeId::SOCOMA)==1);
 assert(w.componentStyle(ThemeComponentRole::Panel,false,false).bevel);
 const auto p=s.componentStyle(ThemeComponentRole::Panel,false,false);
 assert(!p.bevel&&p.material==SurfaceMaterial::Glass&&p.radius==14&&p.shadow);
 const auto b=w.componentStyle(ThemeComponentRole::Button,true,true);assert(b.bevel&&b.sunken);
 const auto ww=w.componentStyle(ThemeComponentRole::Widget,false,true);assert(ww.bevel&&ww.sunken);
 const auto sw=s.componentStyle(ThemeComponentRole::Widget,false,true);assert(sw.accentRail&&sw.focusGlow);
 const ColorToken input{100,120,140,123};
 const ColorToken windowsFill=w.colorTreatment(ThemeColorRole::SurfaceFill,input);
 const ColorToken windowsEdge=w.colorTreatment(ThemeColorRole::SurfaceEdge,input);
 assert(windowsFill.r==input.r&&windowsFill.g==input.g&&windowsFill.b==input.b&&windowsFill.a==input.a);
 assert(windowsEdge.r==input.r&&windowsEdge.g==input.g&&windowsEdge.b==input.b&&windowsEdge.a==input.a);
 const ColorToken socomaFill=s.colorTreatment(ThemeColorRole::SurfaceFill,input);
 const ColorToken socomaEdge=s.colorTreatment(ThemeColorRole::SurfaceEdge,input);
 assert(socomaFill.r==93&&socomaFill.g==113&&socomaFill.b==132&&socomaFill.a==input.a);
 assert(socomaEdge.r==103&&socomaEdge.g==128&&socomaEdge.b==149&&socomaEdge.a==input.a);
 assert(w.shouldUseBeveledSurface(ColorToken{20,20,20,255},24,16));
 assert(!w.shouldUseBeveledSurface(ColorToken{20,20,20,255},23,16));
 assert(!w.shouldUseBeveledSurface(ColorToken{192,192,192,255},64,32));
 assert(!w.shouldUseBeveledSurface(ColorToken{255,0,0,255},64,32));
 assert(!w.shouldUseBeveledSurface(ColorToken{20,20,20,159},64,32));
 assert(!s.shouldUseBeveledSurface(ColorToken{20,20,20,255},64,32));
 const auto wTool=w.chromeStyle(ThemeChromeRole::HeaderTool,0,true,ColorToken{1,2,3,255});
 const auto sToolDefault=s.chromeStyle(ThemeChromeRole::HeaderTool,0,true,ColorToken{1,2,3,255});
 const auto sToolRail=s.chromeStyle(ThemeChromeRole::HeaderTool,1,true,ColorToken{1,2,3,255});
 const auto sToolIdle=s.chromeStyle(ThemeChromeRole::HeaderTool,1,false,ColorToken{1,2,3,255});
 assert(wTool.bevel&&wTool.drawSurface);
 assert(sToolDefault.drawSurface&&sToolDefault.radius==13);
 assert(sToolRail.drawSurface&&sToolRail.accentLine&&sToolRail.accentLineOffsetY==52&&sToolRail.visualOffsetY==-2&&sToolRail.visualHeight==46);
 assert(!sToolIdle.drawSurface&&!sToolIdle.accentLine);
 const auto wBrand=w.chromeStyle(ThemeChromeRole::HeaderBrand,0,false,ColorToken{1,2,3,255});
 const auto sBrand=s.chromeStyle(ThemeChromeRole::HeaderBrand,0,false,ColorToken{1,2,3,255});
 assert(!wBrand.drawSurface&&sBrand.drawSurface);
 const auto wHeader=w.chromeStyle(ThemeChromeRole::HeaderBand,0,false,ColorToken{1,2,3,255});
 const auto sHeader=s.chromeStyle(ThemeChromeRole::HeaderBand,0,false,ColorToken{1,2,3,255});
 assert(wHeader.drawSurface&&wHeader.bevel&&!wHeader.accentLine);
 assert(sHeader.drawSurface&&!sHeader.bevel&&sHeader.accentLine&&sHeader.fill.a==164);
 const auto wWorkspace=w.chromeStyle(ThemeChromeRole::WorkspaceFrame,0,false,ColorToken{1,2,3,255});
 const auto sWorkspace=s.chromeStyle(ThemeChromeRole::WorkspaceFrame,0,false,ColorToken{1,2,3,255});
 assert(wWorkspace.bevel&&wWorkspace.fill.r==192);
 assert(sWorkspace.drawSurface&&!sWorkspace.bevel&&sWorkspace.radius==16);
 const auto wTab=w.chromeStyle(ThemeChromeRole::DockTab,0,true,ColorToken{1,2,3,255});
 const auto sTab=s.chromeStyle(ThemeChromeRole::DockTab,1,true,ColorToken{1,2,3,255});
 assert(wTab.bevel&&wTab.sunken);
 assert(!sTab.bevel&&sTab.accentLine&&sTab.fill.a==178);
 const auto wTile=w.componentStyle(ThemeComponentRole::Tile,true,true);
 const auto sTile=s.componentStyle(ThemeComponentRole::Tile,true,true);
 assert(wTile.bevel&&wTile.radius==0&&!wTile.focusGlow);
 assert(!sTile.bevel&&sTile.radius==14&&sTile.focusGlow);
 const auto sWidget=s.chromeStyle(ThemeChromeRole::WidgetSurface,0,true,ColorToken{1,2,3,255});
 assert(sWidget.drawSurface&&sWidget.fill.r==13&&sWidget.fill.g==29);
 for(const auto role:{TextRole::Display,TextRole::Heading,TextRole::Subheading,
                      TextRole::Body,TextRole::Caption,TextRole::Metadata}) {
  const auto baseline=TypographyFor(role);
  const auto wt=w.typography(role),st=s.typography(role);
  assert(wt.fontScale==baseline.fontScale&&wt.lineHeight==baseline.lineHeight&&wt.maxLines==baseline.maxLines);
  assert(st.fontScale==baseline.fontScale&&st.lineHeight==baseline.lineHeight&&st.maxLines==baseline.maxLines);
 }
 const auto wd=w.createDesignSystem(ColorToken{1,2,3,255}),sd=s.createDesignSystem(ColorToken{4,5,6,255});
 assert(wd.classicChrome&&!wd.glassSurfaces&&wd.colors.accent.r==1);
 assert(sd.glassSurfaces&&!sd.classicChrome&&sd.colors.accent.r==4);
 std::puts("theme_modules_test: ok");
}