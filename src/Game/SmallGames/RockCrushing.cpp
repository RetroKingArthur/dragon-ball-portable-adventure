#include "Game/SmallGames/RockCrushing.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int columns = 5;
constexpr int rows = 3;
constexpr int digits = 4;
constexpr int top = 80;  // where everything begins to fall

// Of a number with four digits, the first one is 0
constexpr int digit_of(int value, int place) {
    constexpr int powers[]{1000, 100, 10, 1};
    return place == 0 ? value / powers[0] : value / powers[place] % 10;
}

}  // namespace

RockCrushing::RockCrushing(const ScreenTools& tools, RockArena& arena, bool in_story, std::function<void()> next)
    : SmallGame(tools, arena, tools.assets.table("small-games/rock-crushing"), in_story, std::move(next)), arena_(arena) {
    const engine::Json table = tools.assets.table("small-games/rock-crushing");
    const engine::Json& rules = table["rules"];
    hurry_when_left_ = rules["hurry_when_left"].whole();
    for (std::size_t i = 0; i < steps_between_stones_.size(); ++i) steps_between_stones_[i] = rules["steps_between_stones"].list().at(i).whole();
    if (!in_story) load_records(tools.saves.now().records.second, table["records"], best_);
}

int RockCrushing::left() const {
    constexpr int wanted = 10;
    return wanted - boulders_.count;
}

int RockCrushing::number() const { return in_story() ? std::max(left(), 0) : points_; }

void RockCrushing::stop_clock(int steps) {
    clock_stands_for_ = steps;
    clock_stands_ = steps != 0;
}

void RockCrushing::move_always() {
    ++steps_;
    if (clock_stands_ && --clock_stands_for_ <= 0) clock_stands_ = false;
}

bool RockCrushing::ready() {
    constexpr int long_enough = 10;
    return ++time_ >= long_enough;
}

void RockCrushing::play() {
    drop_boulders();
    drop_stones();
}

// Two at the same time, never in the same column
void RockCrushing::drop_boulders() {
    constexpr int pause = 120;
    constexpr int at_once = 2;
    constexpr int column_width = 48;
    constexpr int first_column = 96;
    for (Boulder& boulder : falling_)
        if (boulder.thing != RockArena::nothing && arena_.has_gone(boulder.thing)) boulder = {};
    const auto falls = [](const Boulder& boulder) { return boulder.thing != RockArena::nothing; };
    if (++steps_since_boulder_ < pause || std::ranges::count_if(falling_, falls) >= at_once) return;
    steps_since_boulder_ = 0;
    int column = tools().random.next_rest(columns);
    while (std::ranges::any_of(falling_, [&](const Boulder& boulder) { return falls(boulder) && boulder.column == column; })) column = (column + 1) % columns;
    Boulder& free = *std::ranges::find_if_not(falling_, falls);
    free = {arena_.drop_boulder(first_column + column * column_width, top), column};
    arena_.set_order(free.thing, 20);
}

void RockCrushing::drop_stones() {
    constexpr int left_edge = 64;
    constexpr int width = 256;
    if (steps_ % steps_between_stones_[hurries_ ? 1 : 0] != 0) return;
    arena_.drop_stone(left_edge + tools().random.next_below(width), top, hurries_);
}

void RockCrushing::time_is_up() {
    arena_.stop_player();
    arena_.let_nothing_hit_player();
}

void RockCrushing::dim() {
    constexpr int behind_the_numbers = 20;
    arena_.set_player_order(behind_the_numbers);
    for (const Boulder& boulder : falling_)
        if (boulder.thing != RockArena::nothing) arena_.set_order(boulder.thing, behind_the_numbers);
}

void RockCrushing::open_result() {
    constexpr int points_for_boulder = 1000;
    constexpr int points_for_stone = 200;
    points_shown_ = points_ / 10;
    points_ += boulders_.count * points_for_boulder + stones_.count * points_for_stone;
    for (const char* name : {"boulder", "points", "points", "boulders", "boulders", "stone", "points", "points", "stones", "stones", "zero", "times", "score", "score",
                             "score", "score", "score", "title"})
        board().add(name);
    show_counts();
}

bool RockCrushing::show_result(const Input& input) {
    constexpr int before_counting = 60;
    constexpr int after_counting = 20;
    switch (counting_) {
    case Counting::wait:
        if (++time_ >= before_counting) counting_ = Counting::begin;
        break;
    case Counting::begin:
        time_ = 0;
        if (any_button(input)) counts_fast_ = true;
        if (counted_->count != 0)
            counting_ = Counting::count;
        else if (counted_ == &boulders_)
            counted_ = &stones_;
        else
            counting_ = Counting::begin_points;
        break;
    case Counting::count: {
        const bool was_fast = counts_fast_;
        if (any_button(input)) counts_fast_ = true;
        if (++time_ >= (was_fast ? 2 : 8)) count_up(*counted_);
        break;
    }
    case Counting::pause:
        if (any_button(input)) counts_fast_ = true;
        if (++time_ < after_counting && !counts_fast_) break;
        counting_ = counted_ == &boulders_ ? Counting::begin : Counting::begin_points;
        counted_ = &stones_;
        break;
    case Counting::begin_points:
        time_ = 0;
        counts_fast_ = true;
        counting_ = boulders_.count == 0 && stones_.count == 0 ? Counting::begin_read : Counting::points;
        break;
    case Counting::points:
        count_points(input);
        break;
    case Counting::begin_read:
        counting_ = Counting::read;
        break;
    case Counting::read:
        if (input.pressed.has(Action::confirm)) counting_ = Counting::clear;
        break;
    case Counting::clear:
        board().clear();
        counting_ = Counting::end;
        return false;
    case Counting::end:
        return true;
    }
    draw_result();
    return false;
}

void RockCrushing::count_up(Crushed& what) {
    time_ = 0;
    if (++what.shown == what.count) counting_ = Counting::pause;
    show_counts();
    tools().sound.start_effect(count_sound);
}

void RockCrushing::count_points(const Input& input) {
    constexpr int steps = 2;
    constexpr int at_once = 10;
    const int all = points_ / 10;
    bool arrived = false;
    const auto show = [&] {
        show_counts();
        tools().sound.start_effect(count_sound);
        if (arrived) counting_ = Counting::begin_read;
    };
    if (++time_ >= steps) {
        time_ = 0;
        points_shown_ += at_once;
        arrived = points_shown_ == all;
        show();
    }
    if (arrived || !any_button(input)) return;
    points_shown_ = all;
    arrived = true;
    show();
}

void RockCrushing::show_counts() {
    for (const Crushed* what : {&boulders_, &stones_}) {
        board().set(what->sprites, 0, what->shown / 10);
        board().set(what->sprites, 1, what->shown % 10);
    }
    for (int i = 0; i < digits; ++i)
        if (const int digit = digit_of(points_shown_, i); board().shown("score", i) != digit) board().set("score", i, digit);
}

void RockCrushing::draw_result() {
    constexpr int row_height = 30;
    constexpr int zeros_y = 56;
    constexpr int times_y = 62;
    constexpr int times_x = 140;
    constexpr int zero_x = 106;
    constexpr int zero_width = 8;
    constexpr int last_zero_x = 144;
    Board& all = board();
    const auto show_count = [&](const Crushed& what) {
        if (what.shown > 9) all.show(what.sprites, 0);
        all.show(what.sprites, 1);
    };
    all.show("boulder");
    all.show("points", 0);
    all.show("points", 1);
    show_count(boulders_);
    all.show("stone");
    all.show("points", 3);
    show_count(stones_);
    for (int row = 0; row < 2; ++row)
        for (int i = 0; i < 2; ++i) all.show_at("zero", zero_x + i * zero_width, zeros_y + row * row_height);
    for (int row = 0; row < 2; ++row) all.show_at("times", times_x, times_y + row * row_height);
    int least = 1000;
    for (int i = 0; i < digits; ++i, least /= 10)
        if (points_shown_ >= least) all.show("score", i);
    // The last zero
    sprite("score", digits).x = last_zero_x;
    all.show("score", digits);
    all.show("title");
}

int RockCrushing::enter_record() {
    for (int i = 0; i < rows * digits; ++i) board().add("best");
    board().add("best_zero");
    for (int i = 0; i < 3; ++i) board().add("unused");
    for (const char* name : {"line_left", "line", "line_right", "high_score", "ranking"}) board().add(name);
    for (int i = 0; i < rows; ++i) board().add("rank", true);
    const int place = enter(best_, points_ / 10);
    for (int row = 0; row < rows; ++row)
        for (int i = 0; i < digits; ++i) board().set("best", row * digits + i, digit_of(best_[static_cast<std::size_t>(row)], i));
    return place;
}

void RockCrushing::save_records() { store_records(best_, tools().saves.now().records.second); }

void RockCrushing::draw_ranking() {
    constexpr int row_height = 30;
    constexpr int zero_x = 181;
    constexpr int first_y = 60;
    constexpr int line_x = 53;
    constexpr int line_y = 74;
    constexpr int line_width = 136;
    for (int row = 0; row < rows; ++row) board().show("rank", row);
    for (int row = 0; row < rows; ++row) {
        board().show_at("best_zero", zero_x, first_y + row * row_height);
        int least = 1;
        for (int i = digits - 1; i >= 0; --i, least *= 10)
            if (best_[static_cast<std::size_t>(row)] >= least) board().show("best", row * digits + i);
    }
    for (int row = 0; row < rows; ++row) board().show_line(line_x, line_y + row * row_height, line_width);
}

}  // namespace game
