#pragma once
// The whole game, one step (1/60 second) at a time.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Input/Actions.hpp"
#include "Engine/Input/Buttons.hpp"
#include "Game/Menus/ButtonPictures.hpp"
#include "Game/Menus/PlayerChoices.hpp"
#include "Game/Network/NetworkPlay.hpp"
#include "Game/Saving/SaveSpace.hpp"

#include <cstdint>
#include <memory>
#include <string>

namespace engine {
class ShownPicture;
}

namespace game {

struct Parts;

class Game {
public:
    // The converted data have to stay as long as this
    explicit Game(const engine::Assets& assets);
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void start();

    // A step has two halves. In the first one the buttons held now are read and everything moves. Then picture() shows what the step before has prepared (new
    // tiles that this step has loaded are already used in it, as on the original, where all this happens while the picture is on its way to the screen). The second
    // half hands the next picture over.
    void move(std::uint16_t buttons);
    void prepare_picture();

    engine::ShownPicture& picture();
    engine::sound::SoundMachine& sound();
    SavedBytes& saved();
    // What the original does not keep, see StoryPlace
    StoryPlaces& places();
    // What the menus and the texts show from now on
    void show_buttons(const ButtonSigns& signs);
    // The converted data come in another language from now on. Between two steps, while the options are open or nothing has begun yet
    void speak(const std::string& language);
    // Other voices or other music, and back those that were there: they have to stay for some steps, until nobody can hear them any more
    void exchange_voices(engine::sound::SoundLibrary& voices);
    void exchange_music(const std::string& whose, engine::sound::SoundLibrary& music);
    const engine::sound::SoundLibrary& sounds() const;
    // As soon as it is possible, when somebody plays. A button that is pressed before takes it back
    void ask_for_pause();
    // What the page of the options for the picture and the buttons changes. Before the start; it has to stay as long as the game
    void offer_choices(PlayerChoices& choices);
    // The same for other players on other machines; without this nobody can be reached
    void offer_network(NetworkPlay& network);
    // In a match with another machine: its buttons are missing, and nothing has moved for longer than a player does not notice. START leaves
    bool waits_for_other() const;
    // What is in the three saved games, for a list of them
    std::string about_saved() const;
    std::string about_place() const;  // for the log: which place of the story is noted for the game that is played; empty: none
    // Since it was asked the last time or set back
    bool& saved_changed();

    int steps() const { return steps_; }
    // A level, a fight or a small game runs: now nothing should take time
    bool is_played() const;

private:
    void forget_everything();
    void begin();
    void restart_if_asked();
    // False: nothing moves in this step
    bool share_step();

    std::unique_ptr<Parts> parts_;
    engine::Buttons buttons_;
    ButtonPictures button_pictures_;
    bool restart_ = false;
    bool stands_still_ = false;
    int steps_ = 0;
};

}  // namespace game
