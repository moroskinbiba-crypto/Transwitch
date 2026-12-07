#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace desknx::widgets::controllers {

enum class Type : std::uint8_t {
    Unknown,
    ProController,
    JoyConPair,
    JoyConLeft,
    JoyConRight,
    GameCube,
    Retro,
    Handheld,
    Generic
};

struct Controller {
    std::uint8_t player{0}; // 1..8, zero for non-player handheld context
    Type type{Type::Unknown};
};

struct StyleMasks {
    std::uint32_t proController{0};
    std::uint32_t joyConPair{0};
    std::uint32_t joyConLeft{0};
    std::uint32_t joyConRight{0};
    std::uint32_t handheld{0};
    std::uint32_t gameCube{0};
    std::uint32_t retro{0};
    std::uint32_t generic{0};
};

inline Type typeFromStyle(std::uint32_t style,
                          const StyleMasks& masks) noexcept {
    if (style & masks.proController) return Type::ProController;
    if (style & masks.joyConPair) return Type::JoyConPair;
    if (style & masks.joyConLeft) return Type::JoyConLeft;
    if (style & masks.joyConRight) return Type::JoyConRight;
    if (style & masks.handheld) return Type::Handheld;
    if (style & masks.gameCube) return Type::GameCube;
    if (style & masks.retro) return Type::Retro;
    if (style & masks.generic) return Type::Generic;
    return Type::Unknown;
}

constexpr std::size_t MaxControllers = 8;
constexpr std::uint64_t DefaultMaxAgeMs = 12000;

struct Snapshot {
    bool loaded{false};
    bool providerAvailable{false};
    bool handheldControls{false};
    std::array<Controller, MaxControllers> entries{};
    std::uint8_t count{0};
    std::uint64_t updatedAtMs{0};
};

enum class State : std::uint8_t {
    Loading,
    Unavailable,
    Unknown,
    Stale,
    Handheld,
    Empty,
    Ready
};

struct Presentation {
    State state{State::Loading};
    std::uint8_t count{0};
    bool handheldControls{false};
};

inline bool freshAt(std::uint64_t updatedAtMs, std::uint64_t nowMs,
                    std::uint64_t maxAgeMs = DefaultMaxAgeMs) noexcept {
    return updatedAtMs != 0 && nowMs >= updatedAtMs &&
           nowMs - updatedAtMs <= maxAgeMs;
}

inline Presentation evaluate(const Snapshot& snapshot, std::uint64_t nowMs,
                             std::uint64_t maxAgeMs = DefaultMaxAgeMs) noexcept {
    Presentation out{};
    out.count = static_cast<std::uint8_t>(
        std::min<std::size_t>(snapshot.count, MaxControllers));
    out.handheldControls = snapshot.handheldControls;

    if (!snapshot.loaded) {
        out.state = State::Loading;
        return out;
    }
    if (!snapshot.providerAvailable) {
        out.state = State::Unavailable;
        return out;
    }
    if (snapshot.updatedAtMs == 0 || nowMs < snapshot.updatedAtMs) {
        out.state = State::Unknown;
        return out;
    }
    if (!freshAt(snapshot.updatedAtMs, nowMs, maxAgeMs)) {
        out.state = State::Stale;
        return out;
    }
    if (out.count > 0) {
        out.state = State::Ready;
    } else if (out.handheldControls) {
        out.state = State::Handheld;
    } else {
        out.state = State::Empty;
    }
    return out;
}

inline const char* typeName(Type type, bool russian = false) noexcept {
    if (russian) {
        switch (type) {
            case Type::ProController: return "ПРО-КОНТРОЛЛЕР";
            case Type::JoyConPair: return "ПАРА JOY-CON";
            case Type::JoyConLeft: return "ЛЕВЫЙ JOY-CON";
            case Type::JoyConRight: return "ПРАВЫЙ JOY-CON";
            case Type::GameCube: return "GAMECUBE";
            case Type::Retro: return "РЕТРО-КОНТРОЛЛЕР";
            case Type::Handheld: return "ПОРТАТИВНЫЕ КОНТРОЛЛЕРЫ";
            case Type::Generic: return "КОНТРОЛЛЕР";
            case Type::Unknown: default: return "НЕИЗВЕСТНО";
        }
    }
    switch (type) {
        case Type::ProController: return "PRO CONTROLLER";
        case Type::JoyConPair: return "JOY-CON PAIR";
        case Type::JoyConLeft: return "LEFT JOY-CON";
        case Type::JoyConRight: return "RIGHT JOY-CON";
        case Type::GameCube: return "GAMECUBE";
        case Type::Retro: return "RETRO CONTROLLER";
        case Type::Handheld: return "HANDHELD CONTROLS";
        case Type::Generic: return "CONTROLLER";
        case Type::Unknown: default: return "UNKNOWN";
    }
}

} // namespace desknx::widgets::controllers
