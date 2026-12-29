#pragma once
// The end of the story: two fly through the evening while pictures and names go by, then a last page, and what is new from now on.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Screens/Stage.hpp"

#include <array>
#include <memory>

namespace game {

class Ending final : public Screen {
public:
    // Who has played the story to its end
    enum class Hero : std::uint8_t { goku, krillin };

    Ending(const ScreenTools& tools, Hero hero);

    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { start, take_off, brighten, wait_for_light, show_pictures, wait_for_pictures, darken, wait_for_dark, land, show_page, brighten_page,
                                      wait_for_page, read_page, darken_page, wait_for_end, store, tell, wait_for_note, end };
    // The order of the converted data
    enum Figure : std::size_t { rider, cloud, trail, unused, far, far_trail, figures };

    bool flying() const { return state_ < State::land || (state_ == State::land && pause_ > 0); }
    void fly();
    void end_story(const Input& input);
    void prepare_flight();
    void take_off();
    void land();
    void show_page();
    void store();
    void fade(bool in, int steps);
    void finish();

    const ScreenTools& tools_;
    Hero hero_;
    engine::Json data_;
    std::unique_ptr<EndingSky> sky_;
    std::array<engine::Sprite, figures> sprites_;
    std::shared_ptr<bool> pictures_over_ = std::make_shared<bool>(false);
    std::shared_ptr<bool> flyers_leave_ = std::make_shared<bool>(false);
    Note first_note_ = Note::saving;
    std::shared_ptr<NoteCaller> note_;
    std::unique_ptr<Companion> pictures_;
    std::unique_ptr<Companion> names_;
    std::unique_ptr<Companion> fade_;
    std::unique_ptr<Companion> rider_;
    std::unique_ptr<Companion> far_flyer_;
    State state_ = State::start;
    int time_ = 0;
    int pause_ = 0;  // steps before the next state begins
};

}  // namespace game
