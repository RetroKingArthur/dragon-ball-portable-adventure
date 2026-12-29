#include "Backends/Input/SDL/PadNames.hpp"

#include <array>

namespace platforms::sdl {
namespace {

using Labels = std::array<std::string_view, 12>;  // in the order of PadButton

const Labels& labels_of(PadMake make) {
    static constexpr Labels xbox{"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "VIEW", "MENU", "LS", "RS"};
    static constexpr Labels xbox_360{"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "BACK", "START", "LS", "RS"};
    static constexpr Labels playstation_3{"CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "L2", "R2", "SELECT", "START", "L3", "R3"};
    static constexpr Labels playstation_4{"CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "L2", "R2", "SHARE", "OPTIONS", "L3", "R3"};
    static constexpr Labels playstation_5{"CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "L2", "R2", "CREATE", "OPTIONS", "L3", "R3"};
    static constexpr Labels nintendo{"A", "B", "X", "Y", "L", "R", "ZL", "ZR", "MINUS", "PLUS", "LS", "RS"};
    static constexpr Labels gamecube{"A", "B", "X", "Y", "ZL", "Z", "L", "R", "BACK", "START", "LS", "RS"};
    switch (make) {
    case PadMake::xbox_360: return xbox_360;
    case PadMake::playstation_3: return playstation_3;
    case PadMake::playstation_4: return playstation_4;
    case PadMake::playstation_5: return playstation_5;
    case PadMake::nintendo: return nintendo;
    case PadMake::gamecube: return gamecube;
    default: return xbox;
    }
}

bool has_shapes(PadMake make) { return make == PadMake::playstation_3 || make == PadMake::playstation_4 || make == PadMake::playstation_5; }

}  // namespace

std::string_view name_of(PadMake make) {
    if (has_shapes(make)) return "PLAYSTATION";
    switch (make) {
    case PadMake::xbox:
    case PadMake::xbox_360: return "XBOX";
    case PadMake::nintendo: return "NINTENDO";
    case PadMake::gamecube: return "GAMECUBE";
    default: return "CONTROLLER";
    }
}

std::string_view label_of(PadMake make, PadButton button) { return labels_of(make).at(static_cast<std::size_t>(button)); }

engine::ButtonSign sign_of(PadMake make, PadButton button) {
    using Kind = engine::ButtonSign::Kind;
    const std::string_view label = label_of(make, button);
    switch (button) {
    case PadButton::a:
    case PadButton::b:
    case PadButton::x:
    case PadButton::y: {
        constexpr std::array shapes{Kind::cross, Kind::circle, Kind::square, Kind::triangle};
        if (has_shapes(make)) return {shapes[static_cast<std::size_t>(button)], {}};
        return {Kind::round, std::string(label)};
    }
    case PadButton::view:
    case PadButton::menu:
        if (make == PadMake::nintendo) return {Kind::round, button == PadButton::menu ? "+" : "-"};
        // As much as there is room for
        return {Kind::key, std::string(label.substr(0, 3))};
    default: return {Kind::shoulder, std::string(label)};
    }
}

}  // namespace platforms::sdl
