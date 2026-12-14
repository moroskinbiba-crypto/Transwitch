#include <desknx/DesignSystem.hpp>
#include <cassert>
#include <iostream>

int main() {
    using namespace desknx::ui;

    const ColorToken accent{153,112,232,255};
    const DesignSystem socoma=CreateDesignSystem(1,accent);
    assert(socoma.glassSurfaces);
    assert(!socoma.classicChrome);
    assert(socoma.colors.glassMaterials);
    assert(socoma.colors.accent.r==accent.r);
    assert(socoma.colors.accent.g==accent.g);
    assert(socoma.colors.surface.a>0);
    assert(socoma.colors.surface.a<socoma.colors.surfaceElevated.a);
    assert(socoma.colors.surfaceElevated.a<255);
    assert(socoma.layout.cardRadius==16);
    assert(socoma.layout.panelRadius==18);
    assert(socoma.layout.modalRadius==20);
    assert(socoma.layout.buttonRadius==10);
    assert(socoma.colors.minimumTouchTarget==44);\n    assert(socoma.colors.radiusSm==10);\n    assert(socoma.colors.radiusLg==16);\n    assert(socoma.colors.radiusXl==22);

    const DesignSystem windows98=CreateDesignSystem(0,accent);
    assert(!windows98.glassSurfaces);
    assert(windows98.classicChrome);
    assert(!windows98.colors.glassMaterials);
    assert(windows98.colors.accent.r==accent.r);
    assert(windows98.layout.cardRadius==0);
    assert(windows98.layout.panelRadius==0);
    assert(windows98.layout.modalRadius==0);
    assert(windows98.layout.buttonRadius==0);
    assert(windows98.colors.surface.a==255);

    DesignSystem invalid{};
    invalid.layout.unit=-100;
    invalid.layout.pageInset=1000;
    invalid.layout.cardRadius=-5;
    invalid.layout.panelRadius=-1;
    invalid.layout.modalRadius=100;
    invalid.layout.buttonRadius=100;
    invalid.colors.minimumTouchTarget=1;
    invalid.colors.radiusXs=20;
    invalid.colors.radiusSm=-4;
    const auto normalized=normalizeDesignSystem(invalid);
    assert(normalized.layout.unit==2);
    assert(normalized.layout.pageInset==96);
    assert(normalized.layout.cardRadius==0);
    assert(normalized.layout.panelRadius==0);
    assert(normalized.layout.modalRadius==24);
    assert(normalized.layout.buttonRadius==12);
    assert(normalized.colors.minimumTouchTarget==44);
    assert(normalized.colors.radiusXs<=normalized.colors.radiusSm);
    assert(normalized.colors.radiusSm<=normalized.colors.radiusLg);

    std::cout << "Design system tests passed\n";
    return 0;
}
