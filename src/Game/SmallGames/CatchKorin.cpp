#include "Game/SmallGames/CatchKorin.hpp"

namespace game {
namespace {

constexpr int one = 0x10000;
constexpr int rows = 3;

}  // namespace

CatchKorin::CatchKorin(const ScreenTools& tools, KorinArena& arena, bool in_story, std::function<void()> next)
    : SmallGame(tools, arena, tools.assets.table("small-games/catch-korin"), in_story, std::move(next)), arena_(arena) {
    constexpr int wanted_in_story = 10;
    if (in_story) {
        caught_ = wanted_in_story;
        return;
    }
    const engine::Json table = tools.assets.table("small-games/catch-korin");
    load_records(tools.saves.now().records.first, table["records"], best_);
}

void CatchKorin::begin() {
    tools().display.shade_layers(engine::Display::Shade::white, engine::Display::everything, engine::Display::full);
    camera_x_ = arena_.camera_x();
    SmallGame::begin();
}

void CatchKorin::open_arena() {
    sky_x_ = arena_.sky_x() * one;
    arena_.open();
    arena_.put_korin(in_story() ? 0 : 2);
}

// The sky is always on its way
void CatchKorin::move_always() {
    constexpr int wind = 0x9000;
    constexpr int sky_top = 24;
    arena_.hold_sky();
    const int camera_x = arena_.camera_x();
    sky_x_ += (camera_x - camera_x_) * one - wind;
    camera_x_ = camera_x;
    arena_.scroll_sky(sky_x_ >> 16, arena_.camera_y() * 6 / 5 + sky_top);
}

void CatchKorin::go() {
    arena_.let_korin_go();
    tools().display.mix_layers(0, engine::Display::everything, {});
}

void CatchKorin::play() {
    caught_now_ = arena_.korin_was_caught();
    if (caught_now_) caught_ += in_story() ? -1 : 1;
}

bool CatchKorin::should_hurry() const { return caught_ <= 3; }

void CatchKorin::dim() { arena_.set_player_order(16); }

void CatchKorin::open_result() {
    constexpr int fourth_picture = 3;
    Board& all = board();
    for (const char* name : {"goku", "korin", "times", "caught", "caught"}) all.add(name);
    for (int i = 0; i < 2 * rows; ++i) all.add("best");
    for (int i = 0; i < 3; ++i) all.add("unused");
    for (const char* name : {"line_left", "line", "line_right", "score", "high_score", "ranking"}) all.add(name);
    for (int i = 0; i < rows; ++i) all.add("rank", true);
    for (int i = 0; i < fourth_picture; ++i) {
        sprite("korin").time = 0;
        all.animate("korin");
    }
    for (int digit = 0; digit < 2; ++digit) all.animate("caught", digit, fourth_picture);
}

bool CatchKorin::show_result(const Input& input) {
    constexpr int before_counting = 60;
    constexpr int long_enough = 900;
    bool read = false;
    switch (counting_) {
    case Counting::wait:
        if (++time_ >= before_counting) counting_ = Counting::begin;
        break;
    case Counting::begin:
        time_ = 0;
        counting_ = caught_ == 0 ? Counting::begin_read : Counting::count;
        break;
    case Counting::count:
        count_up(input);
        break;
    case Counting::begin_read:
        time_ = 0;
        counting_ = Counting::read;
        break;
    case Counting::read:
        read = ++time_ >= long_enough || any_button(input);
        break;
    }
    draw_result();
    return read;
}

void CatchKorin::count_up(const Input& input) {
    if (++time_ >= (counts_fast_ ? 2 : 8)) {
        time_ = 0;
        if (++counted_ == caught_) {
            counts_fast_ = false;
            counting_ = Counting::begin_read;
        }
        show_count();
        tools().sound.start_effect(count_sound);
    }
    if (any_button(input)) counts_fast_ = true;
}

void CatchKorin::show_count() {
    constexpr int steps = 4;
    const int digits[]{counted_ / 10, counted_ % 10};
    for (int i = 0; i < 2; ++i)
        if (board().shown("caught", i) != digits[i]) board().set("caught", i, digits[i], steps);
}

void CatchKorin::draw_result() {
    for (const char* name : {"goku", "korin", "times"}) board().show(name);
    for (int digit = 0; digit < 2; ++digit) board().show("caught", digit);
    board().show("score");
}

int CatchKorin::enter_record() {
    const int place = enter(best_, caught_);
    for (int row = 0; row < rows; ++row) {
        const int value = best_[static_cast<std::size_t>(row)];
        board().set("best", row * 2, value / 10);
        board().set("best", row * 2 + 1, value % 10);
    }
    return place;
}

void CatchKorin::save_records() { store_records(best_, tools().saves.now().records.first); }

void CatchKorin::draw_ranking() {
    constexpr int x = 70;
    constexpr int first_y = 74;
    constexpr int row_height = 30;
    constexpr int width = 96;
    for (int row = 0; row < rows; ++row) {
        if (board().shown("best", row * 2) != 0) board().show("best", row * 2);
        board().show("best", row * 2 + 1);
    }
    for (int row = 0; row < rows; ++row) board().show("rank", row);
    for (int row = 0; row < rows; ++row) board().show_line(x, first_y + row * row_height, width);
}

}  // namespace game
