#include "Game/Status/StatusDisplay.hpp"

#include "Game/Menus/MenuLayout.hpp"
#include "Game/Texts/SmallDigits.hpp"

#include <algorithm>
#include <utility>

namespace game {
namespace {

constexpr int background = 0;
constexpr int tile_size = 32;
constexpr int sign_palette = 13;
constexpr int edge_palette = 14;
constexpr int face_rows = 4;

constexpr int hits_shown = 64;  // steps
constexpr int ones_x = 162;
constexpr int tens_x = 146;
constexpr int hits_y = 28;

// A step of something that follows: quick when it is far away, and at least 1
int follow(int distance, int shift) { return std::max(distance >> shift, 1); }

std::vector<int> digits_of(std::uint32_t points) { return small_digits::of(small_digits::limit_points(points), 8); }

}  // namespace

StatusDisplay::StatusDisplay(const ScreenTools& tools, LevelCourse& course, BossBars& bars)
    : tools_(tools), course_(course), bars_(bars), signs_(tools), energy_(tools.assets, tools.display), health_tiles_(tools.assets.picture("status/health").tiles) {
    const engine::Json table = tools.assets.table("status");
    const auto numbers = [&](const char* name) {
        std::vector<int> result;
        for (const engine::Json& number : table["hits"][name].list()) result.push_back(number.whole());
        return result;
    };
    tens_place_ = {numbers("x"), numbers("tens_y")};
    ones_y_ = numbers("ones_y");
}

void StatusDisplay::begin() { prepare(); }

void StatusDisplay::prepare() {
    if (course_.shows_nothing()) return;
    constexpr int first_tile = 0x200;
    constexpr int tiles = 144;
    constexpr int boss_tiles = 0x23a;
    const LevelCourse::Player player = course_.player();
    tools_.display.show_background(background, true);
    tools_.display.place(background, {.tiles = 2, .map = 28, .priority = 0});
    health_ = health_shown_ = player.health;
    energy_.set(player.energy);
    tools_.display.fill_map(background, 0, 0, 32, 32, 0);
    tools_.display.load_tiles(background, std::vector<std::uint8_t>(tiles * tile_size), first_tile * tile_size);
    tools_.display.scroll(background, 0, 0);
    load_colours();
    load_face();
    tools_.display.load_tiles(background, tools_.assets.picture("status/boss").tiles, boss_tiles * tile_size);

    const auto sprite = [](engine::AnimationName animation, int x, int y, std::uint32_t tile, int palette) {
        return engine::Sprite{.animation = animation, .x = static_cast<std::int16_t>(x), .y = static_cast<std::int16_t>(y),
                              .place = engine::SpriteList::sprite_tiles + tile * tile_size, .palette = palette, .keeps_colours = true};
    };
    energy_sign_ = sprite({0, 0}, 3, 134, 0xb7, 1);
    tools_.animator.step(energy_sign_);
    ones_ = sprite({33, 0}, ones_x, hits_y, 0x1af, 1);
    tens_ = sprite({33, 0}, tens_x, hits_y, 0x1b8, 1);

    if (course_.was_introduced()) {
        constexpr int after_introduction = 82;
        time_ = after_introduction;
        state_ = State::running;
    } else {
        course_.begin_introduction();
        state_ = State::introducing;
        energy_row_ = 4;
        face_row_ = -face_rows;
    }
    draw_again();
    points_ = player.points;
    digits_ = digits_of(points_);
    if (course_.has_clock()) seconds_ = course_.seconds();
}

void StatusDisplay::load_colours() {
    constexpr int row = engine::Picture::row_of_colours;
    constexpr int beginner = 6;
    const bool is_goku = course_.player().character == 0;
    tools_.palettes.load_background(tools_.assets.picture(is_goku ? "status/goku" : "status/others").colours, edge_palette * row);
    if (is_goku && course_.in_story() && tools_.saves.now().progress.levels <= beginner)
        tools_.palettes.load_background(MenuLayout(tools_.assets, "status").colours("beginner"), (edge_palette + 1) * row);
}

void StatusDisplay::load_face() {
    constexpr int first_tile = 0x200;
    const int character = course_.player().character;
    face_ = tools_.assets.picture(character == 0 ? "status/goku" : character == 1 ? "status/krillin" : "status/others");
    face_.move_tiles(first_tile);
    tools_.display.load_tiles(background, face_.tiles, first_tile * tile_size);
}

void StatusDisplay::draw_face() const {
    const int hidden = -face_row_;
    if (hidden < face_rows) tools_.display.show_rows(face_, background, hidden, face_rows - hidden, 0, 0);
}

void StatusDisplay::draw_part(LevelCourse::Part part) {
    if (part == LevelCourse::Part::face) return draw_face();
    if (course_.shows_nothing()) return;
    const int first_tile = course_.player().character > 1 ? 0x210 : 0x218;
    for (std::size_t i = 0; i < health_cells_.size(); ++i)
        tools_.display.load_tiles(background, std::span(health_tiles_).subspan(static_cast<std::size_t>(health_cells_[i] * tile_size), tile_size),
                                  (first_tile + static_cast<int>(i)) * tile_size);
    if (bars_.seen() != nullptr) bars_.seen()->draw_cells();
}

void StatusDisplay::draw_again() {
    if (course_.paused()) return;
    constexpr int first_row = 4;
    tools_.display.fill_map(background, 0, first_row, 32, 32 - first_row, 0);
    course_.draw_in_blank(LevelCourse::Part::face);
    set_health_cells();
    place_energy();
    energy_.draw(course_.player(), course_.steps(), true);
    if (bars_.seen() != nullptr) bars_.seen()->draw_frame();
    signs_.draw_again();
}

void StatusDisplay::load_sprites() {
    const auto load = [&](engine::Sprite& sprite) {
        sprite.running.variant = 0xff;
        tools_.animator.step(sprite);
    };
    if (tens_.animation.variant != 0) load(tens_);
    load(ones_);
    load(energy_sign_);
}

bool StatusDisplay::step(const Input&) {
    if (state_ == State::waiting) {
        prepare();
        return true;
    }
    if (state_ == State::introducing) {
        introduce();
        return true;
    }
    constexpr int music = 86;
    constexpr int end_of_go = 97;
    if (time_ <= end_of_go) {
        const int song = course_.player().song;
        if (time_ == music && song > 0 && course_.has_music()) tools_.sound.start_or_continue(song);
        if (++time_ > end_of_go && signs_.shows(Sign::go)) signs_.hide_all();
    }
    if (!course_.stands_still() && !course_.paused()) step_signs();
    if (clear_time_ == 0 && !signs_.shows(Sign::time_up) && hits_time_ != 0 && !course_.shows_nothing()) step_hits();
    if (hit_ != LevelCourse::nobody) {
        const LevelCourse::Condition condition = course_.condition(hit_);
        if (condition.gone) hit_ = LevelCourse::nobody;
        if (condition.gone || condition.hits != hits_) hits_ = 0;
    }
    step_health();
    set_health_cells();
    step_energy();
    step_points();
    draw_points();
    if (course_.has_clock()) {
        seconds_ = course_.seconds();
        draw_time();
    }
    return true;
}

void StatusDisplay::introduce() {
    constexpr int fanfare = 30;
    ++time_;
    course_.keep_waiting();
    const auto flash = [&] {
        constexpr engine::Colour white = 0xffff;
        std::array<engine::Colour, engine::Picture::row_of_colours> all;
        all.fill(white);
        tools_.palettes.load_background(all, sign_palette * engine::Picture::row_of_colours);
    };
    if (time_ == 1 && course_.has_music()) tools_.sound.start_or_continue(fanfare);
    if (time_ >= 16 && time_ < 20) {
        ++face_row_;
        draw_again();
    }
    if (time_ >= 26 && time_ < 30) {
        --energy_row_;
        draw_again();
    }
    if (time_ == 40) {
        signs_.show(Sign::ready);
        flash();
    }
    if (time_ == 64) {
        signs_.forget_all();
        signs_.show(Sign::go);
        flash();
    }
    if (time_ == 44 || time_ == 68) signs_.load_colours(engine::Palettes::When::next);
    tools_.sprites.show(energy_sign_);
    if (time_ == 76) {
        course_.end_introduction();
        state_ = State::running;
    }
    draw_points();
}

void StatusDisplay::start_alert() {
    alert_time_ = 96;
    way_time_ = 0;
}

void StatusDisplay::show_the_way(bool left) {
    way_time_ = 192;
    signs_.point_left(left);
    if (!left) alert_time_ = 0;
}

void StatusDisplay::step_signs() {
    constexpr int alert_blink = 16;
    constexpr int way_blink = 32;
    constexpr int alert_sound = 101;
    constexpr int way_sound = 114;
    if (alert_time_ != 0) {
        const bool on = (--alert_time_ & alert_blink) != 0;
        if (on && !signs_.shows(Sign::alert)) {
            if (course_.has_effects()) tools_.sound.start_effect(alert_sound);
            signs_.show(Sign::alert);
        } else if (!on && signs_.shows(Sign::alert)) {
            signs_.hide_alert();
        }
    }
    if (way_time_ != 0) {
        const bool on = (--way_time_ & way_blink) != 0;
        if (on) {
            if (!signs_.shows(Sign::go_on)) {
                if (course_.has_effects()) tools_.sound.start_effect(way_sound);
                signs_.show(Sign::go_on);
            }
            signs_.forget(Sign::hits);
        } else if (signs_.shows(Sign::go_on)) {
            signs_.hide_all();
        }
    }
    if (clear_time_ != 0) {
        if (course_.player().health <= 0) {
            tools_.sound.stop_player(0);
            clear_time_ = 1;
        }
        --clear_time_;
        if (!signs_.shows(Sign::clear)) signs_.show(Sign::clear);
        if (clear_time_ == 0) signs_.hide_all();
    }
    if (course_.has_clock() && course_.clock_ends_it() && course_.seconds() == 0 && !signs_.shows(Sign::time_up) && course_.player().health > 0) {
        signs_.show(Sign::time_up);
        course_.time_is_up();
    }
}

void StatusDisplay::count_hits(LevelCourse::Somebody who, int hits) {
    constexpr int most = 99;
    constexpr int pause = 16;
    if (hit_ != LevelCourse::nobody && hits_ != course_.condition(hit_).hits) hits_ = 0;
    if (hits_ >= hits && hits_wait_ != 0) return;
    hits_ = hits;
    hit_ = who;
    hits_time_ = hits_shown;
    hits_wait_ = pause;
    const int number = std::min(hits_, most);
    ones_.animation.variant = static_cast<std::uint8_t>(number % 10);
    tens_.animation.variant = static_cast<std::uint8_t>(number / 10);
    tens_.running.variant = 0xff;
}

void StatusDisplay::step_hits() {
    if (hits_wait_ != 0) --hits_wait_;
    if (signs_.shows(Sign::go_on)) return;
    if (hits_ > 1) show_hits();
    --hits_time_;
    if ((hits_time_ == 0 || hits_ <= 1) && signs_.shows(Sign::hits)) signs_.hide_hits();
}

void StatusDisplay::show_hits() {
    const auto time = static_cast<std::size_t>(hits_shown - hits_time_);
    const auto& [x, tens_y] = tens_place_;
    const auto put = [](engine::Sprite& sprite, int to_x, int to_y) {
        sprite.x = static_cast<std::int16_t>(to_x);
        sprite.y = static_cast<std::int16_t>(to_y);
    };
    tools_.animator.step(ones_);
    if (tens_.animation.variant != 0) {
        if (time < tens_y.size()) put(tens_, tens_x + x[time], hits_y + tens_y[time]);
        tools_.animator.step(tens_);
        tools_.sprites.show(tens_);
        if (time < ones_y_.size()) put(ones_, ones_x + x[time], hits_y + ones_y_[time]);
    } else if (time < tens_y.size()) {
        put(ones_, ones_x, hits_y + tens_y[time]);
    }
    tools_.sprites.show(ones_);
    if (!signs_.shows(Sign::hits)) signs_.show(Sign::hits);
}

void StatusDisplay::step_health() {
    constexpr int slowness = 5;
    const int now = course_.player().health;
    if (health_shown_ > now)
        health_shown_ = std::max(health_shown_ - follow(health_shown_ - now, slowness), 0);
    else if (health_shown_ < now)
        health_shown_ = std::min(health_shown_ + follow(now - health_shown_, slowness), now);
    health_ = std::min(now, health_shown_);  // what is won comes slowly too
}

void StatusDisplay::set_health_cells() {
    constexpr int points_of_bar = 256;
    constexpr int points_of_pixel = 4;
    const bool blinks = health_shown_ != health_ && (course_.steps() & 2) != 0;
    const int health = blinks ? health_ : health_shown_;
    health_cells_ = HealthGauge::cells(health % points_of_bar / points_of_pixel, health / points_of_bar, 8);
    course_.draw_in_blank(LevelCourse::Part::bars);
}

void StatusDisplay::place_energy() {
    constexpr int cells = 10;
    constexpr int first_row = 18;
    constexpr int first_cell = edge_palette << 12 | 0x230;
    energy_sign_.y = static_cast<std::int16_t>(energy_row_ * 8 + 134);
    if (energy_row_ > 1) return;
    std::array<std::uint16_t, cells + 2> row{};
    for (int i = 0; i < cells; ++i) row[static_cast<std::size_t>(i) + 2] = static_cast<std::uint16_t>(first_cell + i);
    tools_.display.show_cells(background, 0, first_row + energy_row_, row);
}

void StatusDisplay::step_energy() {
    constexpr int full_sound = 106;
    const LevelCourse::Player player = course_.player();
    if (energy_.step(player) && course_.has_effects()) tools_.sound.start_effect(full_sound);
    if (energy_.flashing()) {
        const bool goes_on = energy_.flash();
        energy_sign_.animation.variant = goes_on ? 1 : 0;
        if (!goes_on) energy_.draw(player, course_.steps(), true);
        tools_.animator.step(energy_sign_);
    }
    energy_.draw(player, course_.steps(), false);
    if (!course_.shows_nothing()) tools_.sprites.show(energy_sign_);
}

void StatusDisplay::step_points() {
    if (points_ == course_.player().points) return;
    points_ = course_.player().points;
    const std::vector<int> before = std::exchange(digits_, digits_of(points_));
    if (!course_.gives_lives()) return;
    constexpr int life_sound = 118;
    constexpr int most_lives = 99;
    const auto one_more = [&] {
        auto& lives = tools_.saves.now().lives;
        ++lives;
        if (course_.has_effects()) tools_.sound.start_effect(life_sound);
        if (lives > most_lives) lives = most_lives;
    };
    // At 20,000 and at 50,000 points, and at each 100,000
    if (std::all_of(digits_.begin(), digits_.begin() + 4, [](int digit) { return digit == 0; }))
        for (const int limit : {2, 5})
            if (digits_[4] >= limit && before[4] < limit) one_more();
    if (digits_[3] != before[3]) one_more();
}

void StatusDisplay::draw_digit(int digit, int x, int y) {
    engine::Sprite sprite{.animation = {78, 0}, .frame = 0, .place = small_digits::place_of(digit), .palette = small_digits::palette, .keeps_colours = true};
    sprite.x = static_cast<std::int16_t>(x);
    sprite.y = static_cast<std::int16_t>(y);
    tools_.sprites.show(sprite);
}

void StatusDisplay::draw_points() {
    constexpr int x = 164;
    constexpr int y = 1;
    const bool tens = !course_.is_small_fry();  // points are counted in tens
    // Only what is seen: the digits themselves decide when a life is won
    const std::vector<int> digits = small_digits::without_sign(digits_);
    bool began = false;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        began = began || digits[i] != 0 || (!tens && i + 1 == digits.size());
        if (began) draw_digit(digits[i], x + (static_cast<int>(i) + (tens ? 0 : 1)) * small_digits::width, y);
    }
    if (tens) draw_digit(0, x + 8 * small_digits::width, y);
}

void StatusDisplay::draw_time() {
    constexpr int x = 104;
    constexpr std::uint32_t most = 9999;
    const auto seconds = static_cast<std::uint32_t>(seconds_);
    const std::vector<int> digits = small_digits::without_sign(small_digits::of(seconds > most + 1 ? most : seconds, 4));
    const std::size_t first = digits[0] != 0 ? 0 : 1;
    for (std::size_t i = first; i < digits.size(); ++i) draw_digit(digits[i], x + static_cast<int>(i) * small_digits::width, 0);
    draw_digit(small_digits::clock_sign, x + (static_cast<int>(first) - 1) * small_digits::width, 0);
}

}  // namespace game
