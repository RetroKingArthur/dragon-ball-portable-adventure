#pragma once
// What the options let the player choose and the game itself knows nothing about: how the picture fills the screen, what is played with, and which button does what.
#include "Engine/Input/Actions.hpp"
#include "Engine/Input/ButtonSign.hpp"

#include <optional>
#include <string>

namespace game {

class PlayerChoices {
public:
    virtual ~PlayerChoices() = default;

    // Of texts and pictures, "en" for example. It changes before the next step begins
    virtual std::string language() const { return {}; }
    virtual bool has_languages() const { return false; }  // more than one
    virtual void change_language(int /*by*/) {}           // 1: the next one, -1: the one before
    // Who is heard, in capitals: they do not depend on the language. Heard at once
    virtual std::string voices() const { return {}; }
    virtual bool has_voices() const { return false; }  // more than one
    virtual void change_voices(int /*by*/) {}
    // Whose music, in capitals: the same
    virtual std::string music() const { return {}; }
    virtual bool has_music() const { return false; }  // more than one
    virtual void change_music(int /*by*/) {}
    virtual void keep_language() {}  // and the voices and the music, for the next start

    // Instead of a window; nothing where there are no windows. In a window the picture always keeps its proportions, so there the size makes no difference
    virtual std::optional<bool> full_screen() const { return std::nullopt; }
    virtual void change_full_screen() {}  // can take a moment
    // In capitals, short
    virtual std::string picture_size() const = 0;
    virtual void change_picture_size(int by) = 0;  // 1: the next one, -1: the one before. Seen at once

    // What is beside the picture, in capitals; empty while it fills the screen
    virtual std::string borders() const { return {}; }
    virtual void change_borders() {}

    // What lies over the picture, in capitals; empty where that cannot be chosen
    virtual std::string picture_filter() const { return {}; }
    virtual void change_picture_filter(int /*by*/) {}

    // Of the program, "1.2.3" for example; empty: the menu shows none
    virtual std::string version() const { return {}; }

    // Whether the menu offers to end the program
    virtual bool can_quit() const { return false; }
    virtual void quit() {}  // after this step

    // Where somebody can play with a keyboard or with a controller. All of this can change from step to step
    struct Devices {
        bool can_be_chosen = false;  // there is a controller
        std::string chosen;          // in capitals, short
        bool uses_controller = false;
        bool operator==(const Devices&) const = default;
    };
    virtual Devices devices() const { return {}; }
    virtual void change_device(int /*by*/) {}  // as with the size of the picture
    virtual void keep_device() {}              // for the next start
    virtual engine::ButtonSign sign_of(engine::Action action) const = 0;

    // Of the device that is used now
    virtual bool has_buttons_to_choose() const = 0;
    virtual std::string buttons_of(engine::Action action) const = 0;
    // First forgets what was pressed before. Then, once in each step: whether a button was pressed, which the action has from now on
    virtual void begin_to_wait() = 0;
    virtual bool take_button_for(engine::Action action) = 0;
    virtual void take_usual_buttons() = 0;
    // For the next start, those of every device
    virtual void keep_buttons() = 0;
};

}  // namespace game
