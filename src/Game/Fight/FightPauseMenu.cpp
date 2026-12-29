#include "Game/Fight/FightPauseMenu.hpp"

#include "Game/Fight/LeaveQuestion.hpp"
#include "Game/Menus/QuitLine.hpp"
#include "Game/Texts/OwnWords.hpp"

namespace game {
namespace {

constexpr int palette = 6;
constexpr int move_sound = 100;
constexpr int yes_sound = 101;
constexpr int no_sound = 102;
constexpr int pause_sound = 112;
constexpr std::uint32_t first_place = engine::SpriteList::sprite_tiles + 0x3800;

}  // namespace

void FightPauseMenu::load(const std::vector<FightData::Piece>& pieces) {
    sprites_.clear();
    for (const FightData::Piece& piece : pieces) {
        engine::Sprite& sprite = sprites_.emplace_back();
        sprite.animation = piece.animation;
        // The last line says what is left: the story or the fight
        if (&pieces == &data_.pause_menu && &piece == &pieces.back() && kind_ != Kind::story) ++sprite.animation.variant;
        sprite.running = {sprite.animation.number, 255};
        sprite.kind = engine::Sprite::Kind::see_through;
        sprite.palette = palette;
        sprite.place = first_place + static_cast<std::uint32_t>(first_room_ + piece.room);
        sprite.x = static_cast<std::int16_t>(piece.x);
        sprite.y = static_cast<std::int16_t>(piece.y);
        sprite.keeps_colours = sprites_.size() != 1;
        tools_.animator.step(sprite);
        if (kind_ == Kind::two_players && &pieces == &data_.pause_question && piece.room == leave_question::room) {
            question_ = leave_question::tiles(tools_.letters, tools_.words("BOTH LEAVE THE\nFIGHT. OKAY?"));
            tools_.animator.load_tiles(question_, sprite.place);
        }
    }
}

// One more line above the lower edge, which moves down
void FightPauseMenu::add_quit_line() {
    constexpr int line = 8;
    const FightData::Piece& last_line = data_.pause_menu.back();
    const auto lower_edge = static_cast<std::int16_t>(last_line.y + line);
    for (engine::Sprite& sprite : sprites_)
        if (sprite.y == lower_edge) sprite.y = static_cast<std::int16_t>(sprite.y + line);
    // The frame beside the lines: two pieces, twice as high as a line
    const int beside = data_.pause_menu.front().y + line;
    const std::vector<engine::Sprite> before = sprites_;
    for (std::size_t i = 0; i < before.size(); ++i) {
        const FightData::Piece& piece = data_.pause_menu[i];
        const bool is_text = piece.x == last_line.x;
        if (piece.y == beside && !is_text) sprites_.emplace_back(before[i]).y = static_cast<std::int16_t>(last_line.y);
    }
    engine::Sprite& quit = sprites_.emplace_back(before.back());
    quit.y = lower_edge;
    quit.place += static_cast<std::uint32_t>(sizeof(quit_line::Tiles));
    tools_.animator.load_tiles(quit_line::tiles(tools_.words.language()), quit.place);
    colour_lines();
}

// Of the three lines, the chosen one is bright
void FightPauseMenu::colour_lines() {
    constexpr engine::Colour bright = 0x7fff;
    constexpr engine::Colour dark = 18 << 10;
    const auto of = [&](State line) { return state_ == line || (state_ == State::opens && line == State::at_go_on) ? bright : dark; };
    const std::array colours{of(State::at_go_on), of(State::at_leave), of(State::at_quit)};
    static_assert(quit_line::ink == 10);
    tools_.palettes.load_sprites(colours, palette * 16 + 8);
}

void FightPauseMenu::show() {
    for (engine::Sprite& sprite : sprites_) tools_.sprites.show(sprite);
}

// The lines have colours of their own, which change places
void FightPauseMenu::move_to(State line, bool sounds) {
    if (state_ == line) return;
    constexpr int first_line = palette * 16 + 8;
    const bool is_question = line == State::at_no || line == State::at_yes;
    state_ = line;
    if (has_quit_line() && !is_question)
        colour_lines();
    else
        tools_.palettes.swap_sprite_colours(first_line, first_line + 1, 1);
    if (sounds) tools_.sound.start_effect(move_sound);
}

FightPauseMenu::Answer FightPauseMenu::step(const Input& input) {
    Answer answer;
    switch (state_) {
        case State::opens:
            load(data_.pause_menu);
            if (has_quit_line()) add_quit_line();
            state_ = State::at_go_on;
            break;
        case State::asks:
            load(data_.pause_question);
            state_ = State::at_no;
            break;
        case State::at_go_on:
        case State::at_leave:
        case State::at_quit: answer = choose_way(input); break;
        case State::at_no:
        case State::at_yes: answer = choose_answer(input); break;
    }
    if (!answer.goes_on) show();
    return answer;
}

// One button does not keep the others from working in the same step
FightPauseMenu::Answer FightPauseMenu::choose_way(const Input& input) {
    Answer answer;
    if (input.pressed.has(Action::confirm)) {
        if (state_ == State::at_go_on) {
            tools_.sound.start_effect(no_sound);
            return {.goes_on = true};
        }
        quits_ = state_ == State::at_quit;
        if (asks_again()) {
            state_ = State::asks;
        } else {
            tools_.sound.fade_out(1);
            answer.leaves = true;
        }
        tools_.sound.start_effect(asks_again() ? yes_sound : no_sound);
    }
    if (input.pressed.has(Action::pause)) {
        tools_.sound.start_effect(pause_sound);
        answer.goes_on = true;
        return answer;
    }
    if (state_ == State::asks) return answer;
    if (input.pressed.has(Action::up))
        move_to(state_ == State::at_quit ? State::at_leave : State::at_go_on);
    else if (input.pressed.has(Action::down))
        move_to(state_ != State::at_go_on && has_quit_line() ? State::at_quit : State::at_leave);
    return answer;
}

FightPauseMenu::Answer FightPauseMenu::choose_answer(const Input& input) {
    if (input.pressed.has(Action::confirm)) {
        const bool leaves = state_ == State::at_yes;
        if (leaves)
            tools_.sound.fade_out(1);
        else
            state_ = State::opens;
        tools_.sound.start_effect(leaves ? yes_sound : no_sound);
        return {.leaves = leaves, .to_main_menu = leaves && quits_};
    }
    if (input.pressed.has(Action::pause)) {
        tools_.sound.start_effect(pause_sound);
        return {.goes_on = true};
    }
    if (input.pressed.has(Action::up))
        move_to(State::at_no, true);
    else if (input.pressed.has(Action::down))
        move_to(State::at_yes);
    return {};
}

}  // namespace game
