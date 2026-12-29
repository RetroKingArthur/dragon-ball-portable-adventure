#include "Game/Versus/FighterPicture.hpp"

#include "Game/Scenes/ScenePicture.hpp"

namespace game {
namespace {

constexpr int grandpa_gohan = 4;

class StandingScene final : public ScenePicture::Scene {
public:
    int time() const override { return 0; }
    bool skipped() const override { return false; }
    void picture_is(ScenePicture::Status) override {}
};

}  // namespace

bool FighterPicture::step(const Input&) {
    if (!is_loaded_) {
        load();
    } else if (shown_fighter_ != contestant_.fighter) {
        tools_.display.show_background(background(), false);
        ring_.reset();
        picture_.reset();
        is_loaded_ = false;
    } else if (shown_colours_ != contestant_.other_colours) {
        shown_colours_ = contestant_.other_colours;
        load_colours();
    }
    return true;
}

void FighterPicture::load() {
    constexpr int columns = 32;
    constexpr int rows = 12;
    constexpr int speed = 16 * 256;
    constexpr int never = 3000;
    const bool left = side_ == Side::left;
    is_loaded_ = true;
    shown_fighter_ = contestant_.fighter;
    const FighterLook::Portrait& portrait = looks_[shown_fighter_].portraits[static_cast<std::size_t>(side_)];
    tools_.display.clear_effects();
    picture_ = tools_.stage.open(std::make_unique<ScenePicture>(
        tools_.assets, tools_.display, std::make_unique<StandingScene>(),
        ScenePicture::Look{.picture = portrait.picture,
                           .background = background(),
                           .place = {.tiles = left ? 2 : 3, .map = left ? 20 : 28, .priority = 0, .wide = true},
                           .columns = columns,
                           .rows = rows,
                           .mirrored = portrait.mirrored,
                           .coming = {left ? ScenePicture::Way::slide_right : ScenePicture::Way::slide_left, portrait.from, portrait.to, speed},
                           .effect_layers = 1 << background(),
                           .end = never}));
    load_colours();
    tools_.display.scroll_y(background(), 0);
    if (static_cast<int>(shown_fighter_) == grandpa_gohan) {
        tools_.random.next();  // the original draws one for each figure
        ring_ = tools_.stage.open(std::make_unique<Halo>(tools_, clock_, tiles_, never, left ? Halo::Side::left : Halo::Side::right));
    }
}

void FighterPicture::load_colours() {
    constexpr int colours_of_palette = 16;
    const FighterLook& look = looks_[shown_fighter_];
    tools_.palettes.load_background(contestant_.other_colours ? look.other_colours : look.colours,
                                    look.portraits[static_cast<std::size_t>(side_)].palette * colours_of_palette);
}

}  // namespace game
