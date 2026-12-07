#pragma once

#include <desknx/Model.hpp>
#include <string>

namespace desknx::menu::widgets {

// Creates persisted widget tiles only. Runtime values belong to the shared
// widget-provider layer; this factory deliberately contains no mock telemetry.
class WidgetFactory final {
public:
    static model::Tile createWidgetTile(model::Kind kind, int w = 1, int h = 1) {
        model::Tile tile;
        tile.kind = kind;
        tile.w = w;
        tile.h = h;

        switch (kind) {
            case model::Kind::Clock:
                tile.title = "Clock";
                tile.data = "clock";
                break;
            case model::Kind::Battery:
                tile.title = "Battery";
                tile.data = "battery";
                break;
            case model::Kind::System:
                tile.title = "System";
                tile.data = "system";
                break;
            case model::Kind::Recent:
                tile.title = "Recent";
                tile.data = "recent";
                break;
            case model::Kind::Storage:
                tile.title = "Storage";
                tile.data = "storage";
                break;
            case model::Kind::Calendar:
                tile.title = "Calendar";
                tile.data = "calendar";
                break;
            case model::Kind::Nextendo:
                tile.title = "Nextendo";
                tile.data = "nextendo";
                break;
            case model::Kind::Favorites:
                tile.title = "Favorites";
                tile.data = "favorites";
                break;
            case model::Kind::GameLibrary:
                tile.title = "Game Library";
                tile.data = "game-library";
                break;
            case model::Kind::QuickSettings:
                tile.title = "Quick Settings";
                tile.data = "quick-settings";
                break;
            case model::Kind::NetworkStatus:
                tile.title = "Network Status";
                tile.data = "network-status";
                break;
            case model::Kind::ControllerStatus:
                tile.title = "Controller Status";
                tile.data = "controller-status";
                break;
            default:
                tile.title = "Widget";
                tile.data.clear();
                break;
        }
        return tile;
    }
};

} // namespace desknx::menu::widgets
