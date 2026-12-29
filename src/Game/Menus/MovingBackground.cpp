#include "Game/Menus/MovingBackground.hpp"

namespace game {
namespace {

constexpr int over_the_sea = 162;
constexpr int in_the_menu = 163;
constexpr int skies = 164;  // three: they change with the story
constexpr std::uint32_t only_the_back = 0x300333;
constexpr std::uint32_t back_scrolls_itself = 0x440;

int level_for(Scenery scenery, int story) {
    if (scenery == Scenery::save_slots) return over_the_sea;
    if (scenery == Scenery::menu) return in_the_menu;
    if (story == 0) return skies;
    return story == 1 ? skies + 2 : skies + 1;
}

}  // namespace

MenuLevels::MenuLevels(const engine::Assets& assets) {
    for (int number = over_the_sea; number < skies + 3; ++number) maps_.emplace_back(assets, number);
}

const LevelMap& MenuLevels::map(int number) const { return maps_.at(static_cast<std::size_t>(number - over_the_sea)); }

MovingBackground::MovingBackground(const ScreenTools& tools, const MenuLevels& levels, Level& level, PlacedThings& things, Scenery scenery)
    : tools_(tools), levels_(levels), level_(level), things_(things), scenery_(scenery), number_(level_for(scenery, tools.saves.now().story_state)) {}

MovingBackground::~MovingBackground() {
    things_.close();
    level_.free();
}

bool MovingBackground::step(const Input&) {
    if (ready_)
        move();
    else if (load())
        finish();
    return true;
}

bool MovingBackground::load() {
    constexpr int first_part = 2;
    constexpr int behind_parts = first_part + Level::parts / 2;
    constexpr Point centre{120, 80};
    const Point start = scenery_ == Scenery::title ? Point{32, 32} : Point{1, 1};
    const int now = loading_++;
    if (now == 0) {
        things_.stop();
        level_.set_up_backgrounds();
        level_.clear();
        things_.clear_window();
        level_.set_switches(only_the_back);
    } else if (now == 1) {
        level_.use(levels_.map(number_));
        level_.start_camera(start, centre);
        tools_.display.show_background(static_cast<int>(Layer::front), false);
    } else if (now < behind_parts) {
        level_.load_part(Level::parts / 2 + now - first_part);
        if (now == behind_parts - 1) {
            things_.start(start, {});
            things_.make_always_there();
        }
    } else if (now == behind_parts) {
        for (const Layer layer : {Layer::front, Layer::middle}) tools_.display.show_background(static_cast<int>(layer), false);
        level_.set_switches(back_scrolls_itself);
        if (number_ < skies) level_.scroll(Layer::back) = {0, 32};
    } else {
        return true;
    }
    return false;
}

void MovingBackground::finish() {
    if (scenery_ != Scenery::title) {
        constexpr int background = 0;
        constexpr int palette = 15;
        engine::Picture picture = tools_.assets.picture("112");
        picture.colours = MenuLayout(tools_.assets.table("menus/background")).colours("picture");
        tools_.display.show_background(background, true);
        tools_.display.place(background, {.tiles = 2, .map = 14, .priority = 2});
        tools_.display.show(picture, background, palette);
    }
    level_.camera().shift() = {};
    ready_ = true;
}

void MovingBackground::move() {
    constexpr int pause = 3;
    if (++time_ == pause) {
        time_ = 0;
        ++level_.scroll(Layer::back).x;
    }
    if (number_ >= skies) sky_.step(level_, tools_.display);
    level_.draw_in_blank();
    level_.follow(scenery_ == Scenery::title ? Point{32, 200} : Point{1, 1});
    things_.follow_camera();
}

}  // namespace game
