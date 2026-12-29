#pragma once
// The level in which a small game is played, with the player and what moves in it.
#include <cstdint>

namespace game {

class Arena {
public:
    Arena() = default;
    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;
    virtual ~Arena() = default;

    // The level begins; what is still there of its pictures is loaded in the next steps
    virtual void open() = 0;
    virtual bool loading() const = 0;
    // READY and GO: nobody moves yet
    virtual bool counting_in() const = 0;
    virtual void set_counting_in(bool on) = 0;
    // Its pictures and lists go, before everything else ends
    virtual void free_level() = 0;
    // The small game is over
    virtual void close() = 0;

    virtual int steps() const = 0;  // of all levels
    virtual int camera_x() const = 0;
    virtual int camera_y() const = 0;
    // The sky does not follow the camera in this step, but goes to its place
    virtual void hold_sky() = 0;
    virtual int sky_x() const = 0;
    virtual void scroll_sky(int x, int y) = 0;

    // He does not listen to the buttons any more
    virtual void stop_player() = 0;
    virtual void let_nothing_hit_player() = 0;
    virtual int player_order() const = 0;
    virtual void set_player_order(int order) = 0;

    virtual void flash() = 0;
    // What is shown above goes
    virtual void remove_numbers() = 0;
};

// With Korin, who wants to be caught
class KorinArena : public Arena {
public:
    virtual void put_korin(int strength) = 0;
    virtual void let_korin_go() = 0;
    virtual bool korin_was_caught() const = 0;  // in this step
    virtual void make_korin_stronger() = 0;
    virtual void stop_korin() = 0;
    virtual bool korin_has_stopped() const = 0;
};

// With falling rocks
class RockArena : public Arena {
public:
    using Thing = std::uint32_t;
    static constexpr Thing nothing = 0;

    virtual Thing drop_boulder(int x, int y) = 0;
    virtual void drop_stone(int x, int y, bool is_faster) = 0;
    virtual bool has_gone(Thing boulder) const = 0;
    virtual void set_order(Thing boulder, int order) = 0;
};

}  // namespace game
