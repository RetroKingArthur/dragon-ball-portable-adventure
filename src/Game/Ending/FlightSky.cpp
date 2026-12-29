#include "Game/Ending/FlightSky.hpp"

namespace game {
namespace {

constexpr Point place{32, 200};

}  // namespace

void FlightSky::begin() {
    if (there_) return;
    constexpr int level = 166;
    constexpr Point centre{120, 80};
    constexpr std::uint32_t only_the_back = 0x300333;
    constexpr std::uint32_t back_scrolls_itself = 0x440;
    things_.stop();
    display_.place(static_cast<int>(Layer::back), {.tiles = 0, .map = 31, .priority = 2});
    display_.place(static_cast<int>(Layer::middle), {.tiles = 1, .map = 30, .priority = 2});
    level_.clear();
    things_.clear_window();
    level_.set_switches(only_the_back);
    level_.load(level);
    level_.start_camera(place, centre);
    for (int part = 0; part < Level::parts; ++part) level_.load_part(part);
    things_.start(place, {});
    things_.make_always_there();
    level_.set_switches(back_scrolls_itself);
    level_.camera().shift() = {};
    display_.set_backdrop_black();
    there_ = true;
}

void FlightSky::move() {
    if (!there_) return;
    ++level_.scroll(Layer::back).x;
    sky_.step(level_, display_);
    level_.draw_in_blank();
    level_.follow(place);
    things_.follow_camera();
}

void FlightSky::end() {
    if (!there_) return;
    things_.close();
    level_.free();
    there_ = false;
}

}  // namespace game
