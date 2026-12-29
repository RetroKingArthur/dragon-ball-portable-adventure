#pragma once
// What the screens that open in the middle of a level need from it. While it is paused only they run.

namespace game {

class LevelPause {
public:
    virtual ~LevelPause() = default;

    virtual void begin() = 0;
    // The player's buttons count from now on: what was pressed for the pause is nothing new for him
    virtual void end() = 0;
    // The signs and gauges come back, their colours too, where somebody else has drawn
    virtual void show_status_again() = 0;
    virtual bool shows_hits() const = 0;

    // The pause menu's ways out. The player walks out of the level, and nothing of it is saved
    virtual void leave_to_map() = 0;
    // The level ends at once
    virtual void close_level() = 0;

    // The screen that Select opens takes everything, also the level's colours and sprites
    virtual void give_away() = 0;
    // `character`: who was there before. Another one starts anew on the ground
    virtual void take_back(int character) = 0;
    virtual int character() const = 0;
    virtual int song() const = 0;
    virtual bool has_music() const = 0;
    virtual bool has_effects() const = 0;
};

}  // namespace game
