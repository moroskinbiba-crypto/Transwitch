#include <desknx/UiComponentRules.hpp>
#include <cassert>
#include <iostream>

using desknx::ui::ButtonState;
using desknx::ui::ButtonVariant;
using desknx::ui::resolveButtonPaint;

int main() {
    const auto glassIdle=resolveButtonPaint(ButtonVariant::Glass,{});
    assert(glassIdle.drawFill && !glassIdle.drawEdge);
    assert(!glassIdle.drawAccentRail && !glassIdle.drawFocusRing);

    const auto glassActive=resolveButtonPaint(
        ButtonVariant::Glass,ButtonState{true,false,false});
    assert(glassActive.drawFill && glassActive.drawEdge);

    const auto glassHover=resolveButtonPaint(
        ButtonVariant::Glass,ButtonState{false,false,false,true,false});
    assert(glassHover.drawFill && glassHover.drawEdge);

    const auto glassFocus=resolveButtonPaint(
        ButtonVariant::Glass,ButtonState{false,true,false});
    assert(glassFocus.drawFocusRing && glassFocus.drawEdge);

    const auto railActive=resolveButtonPaint(
        ButtonVariant::Rail,ButtonState{true,false,false});
    assert(railActive.drawFill && railActive.drawAccentRail);
    assert(!railActive.drawEdge);

    const auto railHover=resolveButtonPaint(
        ButtonVariant::Rail,ButtonState{false,false,false,true,false});
    assert(railHover.drawFill && !railHover.drawAccentRail);

    const auto minimalIdle=resolveButtonPaint(ButtonVariant::Minimal,{});
    assert(!minimalIdle.drawFill && !minimalIdle.drawAccentRail);

    const auto chip=resolveButtonPaint(ButtonVariant::Chip,{});
    assert(chip.drawFill && chip.drawEdge);

    const auto focused=resolveButtonPaint(
        ButtonVariant::Solid,ButtonState{false,true,false});
    assert(focused.drawFocusRing && focused.drawEdge);

    const auto pressed=resolveButtonPaint(
        ButtonVariant::Solid,ButtonState{false,false,false,false,true});
    assert(pressed.alphaScale==224);

    const auto activeSolid=resolveButtonPaint(
        ButtonVariant::Solid,ButtonState{true,false,false,false,false});
    assert(activeSolid.drawFill && activeSolid.drawEdge);
    assert(!activeSolid.drawFocusRing);

    const auto disabledSolid=resolveButtonPaint(
        ButtonVariant::Solid,ButtonState{true,true,true,true,true});
    assert(disabledSolid.drawFill);
    assert(!disabledSolid.drawEdge && !disabledSolid.drawFocusRing);
    assert(disabledSolid.alphaScale==112);

    const auto disabled=resolveButtonPaint(
        ButtonVariant::Chip,ButtonState{true,true,true,true,true});
    assert(disabled.drawFill && disabled.drawEdge);
    assert(!disabled.drawFocusRing);
    assert(disabled.alphaScale==112);

    const auto disabledRail=resolveButtonPaint(
        ButtonVariant::Rail,ButtonState{true,true,true,true,true});
    assert(!disabledRail.drawFill && !disabledRail.drawAccentRail);
    assert(!disabledRail.drawFocusRing);
    assert(disabledRail.alphaScale==112);

    std::cout << "UI component rules tests passed\n";
    return 0;
}
