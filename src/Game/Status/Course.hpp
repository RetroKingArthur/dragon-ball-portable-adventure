#pragma once
// What the display at the edges of the screen has to know of the level and of those who are in it.
#include <cstdint>
#include <optional>

namespace game {

class LevelCourse {
public:
    LevelCourse() = default;
    LevelCourse(const LevelCourse&) = delete;
    LevelCourse& operator=(const LevelCourse&) = delete;
    virtual ~LevelCourse() = default;

    virtual int steps() const = 0;
    virtual int difficulty() const = 0;
    virtual bool in_story() const = 0;
    // Only the time counts there, not the points
    virtual bool is_small_fry() const = 0;
    virtual bool gives_lives() const = 0;
    virtual bool has_music() const = 0;
    virtual bool has_effects() const = 0;

    // A scene, the pause or something that holds everybody
    virtual bool stands_still() const = 0;
    // Nothing is shown any more, or not yet
    virtual bool shows_nothing() const = 0;
    virtual bool paused() const = 0;
    // READY and GO come only once
    virtual bool was_introduced() const = 0;
    virtual void begin_introduction() = 0;
    virtual void keep_waiting() = 0;
    virtual void end_introduction() = 0;

    virtual bool has_clock() const = 0;
    virtual int seconds() const = 0;
    // When no second is left the player has lost
    virtual bool clock_ends_it() const = 0;
    virtual void time_is_up() = 0;

    struct Player {
        int health = 0;
        int energy = 0;    // 256 for each cell
        int cells = 0;     // that he can have
        int charging = 0;  // for the next wave
        std::uint32_t points = 0;
        int character = 0;
        int song = 0;
    };
    virtual Player player() const = 0;

    // Somebody who is hit, or a boss
    using Somebody = std::uint32_t;
    static constexpr Somebody nobody = 0;
    struct Condition {  // of nobody: nothing
        int health = 0;
        int hits = 0;  // in a row
        bool gone = false;
    };
    virtual Condition condition(Somebody who) const = 0;

    // They are drawn in the pause between two pictures
    enum class Part : std::uint8_t { face, bars };
    virtual void draw_in_blank(Part part) = 0;
};

}  // namespace game
