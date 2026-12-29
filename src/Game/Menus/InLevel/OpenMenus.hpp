#pragma once
// The two screens that the player can open in a level: the pause menu, and with Select what he has found.
#include "Game/Menus/InLevel/LevelPause.hpp"

namespace game {

struct Parts;

class OpenMenus final : private LevelPause {
public:
    explicit OpenMenus(Parts& parts) : parts_(parts) {}

    // Nothing happens in moments in which nobody can pause
    void open_pause();
    void open_collection();

private:
    bool is_closed() const;
    LevelPause& pause() { return *this; }
    void begin() override;
    void end() override;
    void show_status_again() override;
    bool shows_hits() const override;
    void leave_to_map() override;
    void close_level() override;
    void give_away() override;
    void take_back(int character) override;
    int character() const override;
    int song() const override;
    bool has_music() const override;
    bool has_effects() const override;
    void change_character(int before);

    Parts& parts_;
};

}  // namespace game
