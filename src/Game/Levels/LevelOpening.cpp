#include "Game/Levels/LevelOpening.hpp"

namespace game {

void LevelOpening::begin() {
    constexpr Point centre{120, 96};
    constexpr PlacedThings::Window window{.x = -160, .y = -136, .width = 320, .height = 280};
    level_.set_opening(true);
    level_.set_loading(true);
    level_.set_up_backgrounds();
    level_.clear();
    level_.load(player_.level());
    put_player_at_entrance();
    level_.start_camera(player_.place(), centre);
    player_.show_status();
    things_.start(player_.place(), window);
    things_.make_always_there();
}

void LevelOpening::put_player_at_entrance() {
    constexpr int entrance = 153;
    for (const ThingPlace& thing : level_.map().things())
        if (thing.kind == entrance && thing.colour == player_.entrance()) return player_.stand_at({thing.x, thing.y});
}

bool LevelOpening::step(const Input&) {
    if (part_ == Level::parts) return false;
    level_.load_part(part_++);
    if (part_ == Level::parts) level_.set_loading(false);
    return true;
}

}  // namespace game
