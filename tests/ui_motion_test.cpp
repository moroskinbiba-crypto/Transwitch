#include <desknx/UiMotion.hpp>

#include <cassert>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <iostream>

using desknx::ui::motion::easeInOutCubic;
using desknx::ui::motion::fadeAlpha;
using desknx::ui::motion::pingPongEase;
using desknx::ui::motion::transitionProgress;

static bool near(float a, float b) {
    return std::fabs(a-b) < 0.001f;
}

// Regression guard for the "fonts keep flickering" report: steady-state UI
// must not contain looping per-frame animated alpha. The 1Hz sine pulse in
// focusAccent() and the pingPongEase pulse in drawSelectionFrame() were the
// culprits; both are now static (only one-shot transitions remain).
static void test_steady_state_has_no_looping_pulse() {
    std::ifstream src("source/main.cpp");
    if(!src) return;  // only enforced when run from the repository root
    const std::string code((std::istreambuf_iterator<char>(src)),
                            std::istreambuf_iterator<char>());
    auto bodyOf=[&](const std::string& signature)->std::string {
        const size_t start=code.find(signature);
        assert(start!=std::string::npos);
        const size_t end=code.find("\n}\n",start);
        assert(end!=std::string::npos);
        std::string body=code.substr(start,end-start);
        std::string stripped;
        std::istringstream lines(body);
        std::string line;
        while(std::getline(lines,line)) {
            const size_t comment=line.find("//");
            if(comment!=std::string::npos) line=line.substr(0,comment);
            stripped+=line;
        }
        return stripped;
    };
    assert(bodyOf("Color focusAccent()").find("SDL_GetTicks")==std::string::npos);
    assert(bodyOf("void drawSelectionFrame").find("pingPongEase")==std::string::npos);
}

int main() {
    assert(near(easeInOutCubic(-1.0f),0.0f));
    assert(near(easeInOutCubic(0.0f),0.0f));
    assert(near(easeInOutCubic(0.5f),0.5f));
    assert(near(easeInOutCubic(1.0f),1.0f));
    assert(near(easeInOutCubic(2.0f),1.0f));

    assert(near(transitionProgress(100,100,150),0.0f));
    assert(near(transitionProgress(175,100,150),0.5f));
    assert(near(transitionProgress(250,100,150),1.0f));
    assert(near(transitionProgress(16,0xFFFFFFF0u,64),0.5f));
    assert(near(transitionProgress(42,42,0),1.0f));

    assert(fadeAlpha(0,150,70)==70);
    assert(fadeAlpha(75,150,70)==35);
    assert(fadeAlpha(150,150,70)==0);
    assert(fadeAlpha(1,0,70)==0);

    assert(near(pingPongEase(0,1000),0.0f));
    assert(near(pingPongEase(250,1000),0.5f));
    assert(near(pingPongEase(500,1000),1.0f));
    assert(near(pingPongEase(750,1000),0.5f));
    assert(near(pingPongEase(1000,1000),0.0f));
    assert(near(pingPongEase(0,1),1.0f));

    test_steady_state_has_no_looping_pulse();
    std::cout << "UI motion tests passed\n";
    return 0;
}
