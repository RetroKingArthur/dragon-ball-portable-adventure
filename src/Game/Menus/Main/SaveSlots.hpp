#pragma once
// The three saved games: goes on with one, or starts a new one with a difficulty.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Menus/MenuSprites.hpp"

namespace game {

class SaveSlots final : public Screen {
public:
    SaveSlots(const ScreenTools& tools, int cursor);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State { load, fade_in, choose, begin_fade_out, fade_out, leave };
    enum class Decision { none, slot, back };
    static constexpr int count = SavedGames::slots;

    struct Slot {
        enum class Use { empty, choosing, used };
        Use use = Use::empty;
        int difficulty = 0;
        bool finished = false;  // a mark for the first story, one for everything found
        bool complete = false;
        std::array<int, 4> play_time{};  // digits: hours, minutes

        engine::Sprite frame, name, difficulty_text;
        std::array<engine::Sprite, 2> marks;
        std::array<engine::Sprite, 5> time;
    };

    void load();
    void add_sprites(int part);
    void read(int number);

    Decision react(const Input& input);
    void choose_difficulty(const Input& input);
    void move_cursor(const Input& input);
    void colour_slots();
    bool start_slot();
    void leave();

    static int y_of(int number) { return 63 + number * 33; }
    void draw();
    void draw_slot(int number);
    void draw_play_time(int number);
    void draw_difficulties();

    const ScreenTools& tools_;
    MenuLayout layout_;
    engine::AnimationName new_game_;  // the word in an empty one
    engine::Fade fade_;
    MenuSprites sprites_;
    State state_ = State::load;
    int loaded_ = 0;  // parts; one each step
    int cursor_;
    Decision decision_ = Decision::none;
    std::array<Slot, count> slots_;
    std::array<engine::Sprite, 2> title_, buttons_;
    engine::Sprite left_, right_, hand_, confirm_;
    std::unique_ptr<Companion> background_;
};

}  // namespace game
