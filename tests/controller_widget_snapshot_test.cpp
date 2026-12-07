#include <desknx/ControllerStatus.hpp>
#include <cassert>
#include <cstdio>
#include <string>

int main() {
    using namespace desknx::widgets::controllers;

    Snapshot snapshot{};
    assert(evaluate(snapshot, 1000).state == State::Loading);

    snapshot.loaded = true;
    assert(evaluate(snapshot, 1000).state == State::Unavailable);

    snapshot.providerAvailable = true;
    assert(evaluate(snapshot, 1000).state == State::Unknown);

    snapshot.updatedAtMs = 100;
    assert(evaluate(snapshot, 1000).state == State::Empty);
    snapshot.handheldControls = true;
    assert(evaluate(snapshot, 1000).state == State::Handheld);

    snapshot.entries[0] = Controller{1, Type::ProController};
    snapshot.entries[1] = Controller{2, Type::JoyConPair};
    snapshot.count = 2;
    auto view = evaluate(snapshot, 1000);
    assert(view.state == State::Ready && view.count == 2);
    assert(view.handheldControls);
    assert(typeName(snapshot.entries[0].type) == std::string("PRO CONTROLLER"));
    assert(typeName(snapshot.entries[1].type) == std::string("JOY-CON PAIR"));

    snapshot.count = 255; // malformed provider input is bounded to array capacity
    view = evaluate(snapshot, 1000);
    assert(view.count == MaxControllers);

    assert(evaluate(snapshot, 12100).state == State::Ready); // inclusive TTL
    assert(evaluate(snapshot, 12101).state == State::Stale);
    assert(evaluate(snapshot, 99).state == State::Unknown);

    assert(typeName(Type::JoyConLeft) == std::string("LEFT JOY-CON"));
    const StyleMasks masks{1u<<0,1u<<1,1u<<2,1u<<3,1u<<4,
        1u<<5,(1u<<6)|(1u<<7),1u<<8};
    assert(typeFromStyle(1u<<0,masks)==Type::ProController);
    assert(typeFromStyle(1u<<1,masks)==Type::JoyConPair);
    assert(typeFromStyle(1u<<2,masks)==Type::JoyConLeft);
    assert(typeFromStyle(1u<<3,masks)==Type::JoyConRight);
    assert(typeFromStyle(1u<<4,masks)==Type::Handheld);
    assert(typeFromStyle(1u<<5,masks)==Type::GameCube);
    assert(typeFromStyle(1u<<7,masks)==Type::Retro);
    assert(typeFromStyle(1u<<8,masks)==Type::Generic);
    assert(typeFromStyle(0,masks)==Type::Unknown);
    assert(typeFromStyle((1u<<0)|(1u<<1),masks)==Type::ProController);
    Controller battery{};
    battery.type=Type::ProController;
    assert(assignSingleBattery(battery,true,0,false));
    assert(battery.batteryAvailable && battery.batteryLevel==0);
    assert(assignSingleBattery(battery,true,4,true));
    assert(battery.batteryLevel==4 && battery.charging);
    assert(!assignSingleBattery(battery,false,3,false));
    assert(!battery.batteryAvailable);
    assert(!assignSingleBattery(battery,true,5,false));
    assert(!battery.batteryAvailable);
    battery.type=Type::GameCube;
    assert(!assignSingleBattery(battery,true,4,false));
    assert(!battery.batteryAvailable);

    Controller pair{};
    pair.type=Type::JoyConPair;
    assert(assignSplitBattery(pair,true,3,true,true,2,false));
    assert(pair.leftBatteryAvailable && pair.leftBatteryLevel==3 && pair.leftCharging);
    assert(pair.rightBatteryAvailable && pair.rightBatteryLevel==2 && !pair.rightCharging);
    assert(assignSplitBattery(pair,false,9,false,true,4,true));
    assert(!pair.leftBatteryAvailable);
    assert(pair.rightBatteryAvailable && pair.rightBatteryLevel==4);
    pair.type=Type::ProController;
    assert(!assignSplitBattery(pair,true,4,false,true,4,false));

    assert(typeName(Type::JoyConRight) == std::string("RIGHT JOY-CON"));
    assert(typeName(Type::GameCube) == std::string("GAMECUBE"));
    assert(typeName(Type::Retro) == std::string("RETRO CONTROLLER"));
    assert(typeName(Type::Generic) == std::string("CONTROLLER"));
    Snapshot handheldOnly{};
    handheldOnly.loaded=true;
    handheldOnly.providerAvailable=true;
    handheldOnly.handheldControls=true;
    handheldOnly.updatedAtMs=100;
    handheldOnly.entries[0]={0,Type::Handheld};
    handheldOnly.count=1;
    const auto handheldView=evaluate(handheldOnly,1000);
    assert(handheldView.state==State::Ready);
    assert(handheldView.count==1 && handheldView.handheldControls);
    assert(handheldOnly.entries[0].player==0);

    Controller handheldBattery{};
    handheldBattery.type=Type::Handheld;
    assert(assignSplitBattery(handheldBattery,true,4,false,true,3,true));
    assert(handheldBattery.leftBatteryAvailable && handheldBattery.leftBatteryLevel==4);
    assert(handheldBattery.rightBatteryAvailable && handheldBattery.rightBatteryLevel==3);

    assert(typeName(Type::JoyConPair, true) == std::string("ПАРА JOY-CON"));
    assert(typeName(Type::ProController, true) == std::string("ПРО-КОНТРОЛЛЕР"));

    std::puts("controller_widget_snapshot_test: ok");
    return 0;
}
