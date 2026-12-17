#include <desknx/Model.hpp>
#include <desknx/WidgetConfig.hpp>
#include <WidgetFactory.hpp>
#include <cassert>
#include <cstdio>

int main() {
    using desknx::model::Kind;
    using desknx::model::typeCode;
    using desknx::model::parseKind;

    assert(typeCode(Kind::Clock) == "C");
    assert(typeCode(Kind::Battery) == "B");
    assert(typeCode(Kind::System) == "S");
    assert(typeCode(Kind::Recent) == "R");
    assert(typeCode(Kind::Storage) == "V");
    assert(typeCode(Kind::Calendar) == "A");
    // Retired identifiers stay inert and keep their original code for layout round-trip.
    assert(parseKind("X") == Kind::Unsupported);
    assert(parseKind("P") == Kind::Unsupported);
    desknx::model::Tile legacyX{};
    legacyX.kind = Kind::Unsupported;
    legacyX.unknownTypeCode = "X";
    assert(typeCode(legacyX) == "X");
    assert(typeCode(Kind::Favorites) == "F");
    assert(typeCode(Kind::GameLibrary) == "L");
    assert(typeCode(Kind::QuickSettings) == "Q");
    assert(typeCode(Kind::NetworkStatus) == "W");
    assert(typeCode(Kind::ControllerStatus) == "D");
    assert(parseKind("W") == Kind::NetworkStatus);
    assert(parseKind("D") == Kind::ControllerStatus);

    desknx::model::Tile unknown{};
    unknown.kind = Kind::Unsupported;
    unknown.unknownTypeCode = "Z";
    assert(typeCode(unknown) == "Z");

    const auto config = desknx::widgets::defaults(Kind::ControllerStatus);
    assert(config.style == 0);
    assert(config.refreshSeconds == 15);
    assert(config.flags == 3u);
    assert(config.itemCount == 6);

    const auto parsed = desknx::widgets::parse(
        Kind::ControllerStatus, "W1;S=2;R=30;F=5;N=4");
    assert(parsed.style == 2);
    assert(parsed.refreshSeconds == 30);
    assert(parsed.flags == 5u);
    assert(parsed.itemCount == 4);
    assert(desknx::widgets::serialize(parsed) == "W1;S=2;R=30;F=5;N=4");

    const auto tile = desknx::menu::widgets::WidgetFactory::createWidgetTile(
        Kind::ControllerStatus, 2, 1);
    assert(tile.kind == Kind::ControllerStatus);
    assert(tile.title == "Controller Status");
    assert(tile.data == "controller-status");
    assert(tile.w == 2 && tile.h == 1);

    std::puts("controller_widget_model_test: ok");
    return 0;
}
