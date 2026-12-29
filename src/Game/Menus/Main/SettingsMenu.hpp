#pragma once
// The options: collection, sound test (when it has been earned), language, voices and music (when there are several), size of the picture, keyboard or controller (while there is one), a page for the buttons, erasing the saved game.
#include "Engine/Renderer/Fades/Fade.hpp"
#include "Game/Menus/LineList.hpp"
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Menus/PlayerChoices.hpp"

#include <vector>

namespace game {

// From the main menu or the collection
std::unique_ptr<Screen> make_options(const ScreenTools& tools);

class SettingsMenu final : public Screen {
public:
    explicit SettingsMenu(const ScreenTools& tools);

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State { load, wait_for_background, fade_in, options, box, buttons, wait_for_button, wait_for_release, begin_fade_out, fade_out, leave };
    enum class Entry { collection, sound_test, language, voices, music, full_screen, picture_size, borders, picture_filter, device, buttons, erase };
    enum class Next { main_menu, collection, title };

    void load();
    void load_sprites();
    void react_to_options(const Input& input);
    void change_speech(Entry entry, int by);
    void end_example();
    void change_size(int by);
    void change_device(int by);
    void change_filter(int by);
    void list_entries();
    void list_again();
    void follow_devices();
    void follow_language();
    void open_box();
    void box();
    void react_to_buttons(const Input& input);
    void wait_for_button();
    void show_new_buttons();
    bool move(const Input& input, LineList& list);
    void leave();
    void leave_for(Next next);

    void write_options();
    void write_buttons();
    void show(const LineList& list);
    void draw();
    bool is_on_buttons() const { return state_ == State::buttons || state_ == State::wait_for_button || state_ == State::wait_for_release; }

    const ScreenTools& tools_;
    PlayerChoices& choices_;
    MenuLayout layout_;
    engine::Fade fade_;
    MenuSprites sprites_;
    MenuPanel panel_;
    std::vector<Entry> entries_;  // the lines of options_
    LineList options_, buttons_;
    std::string language_;  // that is shown
    std::optional<bool> is_full_;  // as it is written
    PlayerChoices::Devices devices_;  // as they are shown
    State state_ = State::load;
    Next next_ = Next::main_menu;
    int waited_ = 0;
    bool plays_example_ = false;  // of the music that was chosen, instead of that of the menu
    std::uint8_t answer_ = 0;  // of the box

    std::array<engine::Sprite, 2> title_, signs_;
    engine::Sprite hand_;
    std::unique_ptr<Companion> background_;
    std::unique_ptr<Companion> box_;
};

}  // namespace game
