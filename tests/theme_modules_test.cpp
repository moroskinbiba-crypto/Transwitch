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
 const auto wd=w.createDesignSystem(ColorToken{1,2,3,255}),sd=s.createDesignSystem(ColorToken{4,5,6,255});
 assert(wd.classicChrome&&!wd.glassSurfaces&&wd.colors.accent.r==1);
 assert(sd.glassSurfaces&&!sd.classicChrome&&sd.colors.accent.r==4);
 std::puts("theme_modules_test: ok");
}