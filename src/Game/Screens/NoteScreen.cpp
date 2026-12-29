#include "Game/Screens/NoteScreen.hpp"

#include <algorithm>
#include <map>

namespace game {
namespace {

constexpr int book = 18;
constexpr int saving = static_cast<int>(Note::saving);
constexpr int saved = saving + 1;  // the text that follows
constexpr int end_of_box = 3000;
constexpr int lines_higher = 48;  // than in a scene

// Bits of the main menu
constexpr std::uint8_t bosses_are_there = 0x10;
constexpr std::uint8_t characters_are_there = 0x80;

bool has_all_characters(const Unlocks::Bits& bits) {
    constexpr int first = 18;
    constexpr int last = 24;
    for (int number = first; number <= last; ++number)
        if (!Unlocks::has(bits, number)) return false;
    return true;
}

// Before the game is saved it is told what else has become possible
Note due_note(Save& save, Note wanted) {
    if (wanted != Note::saving) return wanted;
    if ((save.unlocks.menu & bosses_are_there) == 0 && save.unlocks.missing() == 0) {
        save.unlocks.menu |= bosses_are_there;
        return Note::bosses;
    }
    if ((save.unlocks.menu & characters_are_there) == 0 && (has_all_characters(save.unlocks.stored) || has_all_characters(save.unlocks.found))) {
        save.unlocks.menu |= characters_are_there;
        return Note::characters_in_extras;
    }
    return wanted;
}

void find_thing(SavedGames& saves, Note note) {
    static const std::map<Note, int> things{{Note::flying_nimbus, 3}, {Note::jackies_wig, 36}, {Note::hand_grenade, 38}, {Note::gohans_hat, 37},
                                            {Note::shens_hat, 39},    {Note::hot_pot, 40},     {Note::mechagoggles, 41}};
    if (const auto thing = things.find(note); thing != things.end()) saves.now().find(thing->second);
    if (note != Note::characters_in_extras) return;
    saves.now().unlocks.menu |= characters_are_there;
    saves.find_sound_test();
}

}  // namespace

NoteScreen::NoteScreen(const ScreenTools& tools, Note note, std::shared_ptr<NoteCaller> caller, std::function<void()> then)
    : tools_(tools),
      caller_(std::move(caller)),
      then_(std::move(then)),
      text_(static_cast<int>(due_note(tools.saves.now(), note))),
      box_(tools, clock_, book, engine::SpriteList::sprite_tiles, TextBox::Mark::loads, lines_higher),
      fade_(tools.display) {}

void NoteScreen::begin() {
    static constexpr engine::Colour black[]{0};
    tools_.display.begin_with_sprites(false);
    tools_.palettes.load_background(black, 0);
}

bool NoteScreen::step(const Input& input) {
    switch (state_) {
    case State::start:
        fade_.begin_in(engine::Display::Shade::black);
        box_.open(end_of_box);
        box_.wait_below();
        state_ = State::arrive;
        break;
    case State::arrive: arrive(); break;
    case State::read:
        if (read(input) || (caller_ && !caller_->busy())) state_ = State::begin_fade_out;
        break;
    case State::begin_fade_out:
        fade_.begin_out(engine::Display::Shade::black);
        state_ = State::fade_out;
        break;
    case State::fade_out:
        if (fade_.step()) state_ = State::end;
        break;
    case State::end:
        end();
        return false;
    }
    return true;
}

void NoteScreen::arrive() {
    constexpr int speed = 4;
    const bool bright = fade_.step();
    const bool box_is_there = box_.move_in(speed);
    if (!bright || !box_is_there) return;
    box_.begin(text_);
    begun_ = true;
    if (caller_ && !caller_->busy()) caller_->set_busy(true);
    state_ = State::read;
}

bool NoteScreen::read(Input input) {
    if (text_ == saving) box_.hide_mark();
    box_.draw();
    if (text_stays_ > 0) --text_stays_;
    // Nobody has to press a button for this one
    if (text_ == saving && text_stays_ == 0) {
        input.pressed = {};
        input.pressed.set(Action::confirm, true);
    }
    if (!begun_) box_.begin(text_);
    begun_ = true;
    if (!box_.step(input)) return false;
    if (text_ == saving) {
        save_game();
        return false;
    }
    if (text_stays_ > 0) return false;
    clock_.set_time(end_of_box);
    return true;
}

void NoteScreen::save_game() {
    constexpr int at_least = 8;
    box_.rewind_mark();
    text_ = saved;
    begun_ = false;
    tools_.saves.write_progress();
    text_stays_ = at_least;
}

void NoteScreen::end() {
    tools_.display.clear_effects();
    tools_.sound.stop_all();
    if (text_ != saved) {
        find_thing(tools_.saves, static_cast<Note>(text_));
        tools_.stage.start(std::make_unique<NoteScreen>(tools_, Note::saving, caller_, then_));
        return;
    }
    if (caller_) caller_->set_busy(false);
    if (then_) then_();
}

}  // namespace game
