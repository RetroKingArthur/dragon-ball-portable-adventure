#pragma once
// Who touches whom in this step, and whether it counts.
#include "Engine/Core/Maths/Random.hpp"
#include "Game/Things/Body.hpp"

#include <optional>
#include <vector>

namespace game {

// Somebody whose boxes can meet those of others
class Touchable {
public:
    enum class Box : std::uint8_t { body, strike };

    // Bits of what a box does, and of what does nothing to it. The lowest three are a strength: what is weaker does not count.
    enum Bits : std::uint32_t {
        strength = 0x7,
        ways = 0x1fdf8,
        can_be_struck_off = 0x20,
        lasts = 0x20000,  // only something that can be struck off uses it up
        stops_shortly = 0x20000000,
        goes_on = 0x40000000,  // it stays on the list for others
    };
    struct Power {
        std::uint32_t does = 0;
        std::uint32_t nothing_from = 0;
    };

    Touchable() = default;
    Touchable(const Touchable&) = delete;
    Touchable& operator=(const Touchable&) = delete;
    virtual ~Touchable() = default;

    virtual bool takes_part() const = 0;
    virtual bool is_from(const Touchable& other) const = 0;  // `other` has made it
    virtual std::optional<Area> box(Box box) const = 0;      // in the level, in pixels
    virtual Power power(Box box) const = 0;
    virtual bool guards() const = 0;

    // The box that has met another one
    virtual void use(Box box) = 0;
    virtual bool is_used_up() const = 0;
    // It counts from the end of the check on
    virtual void use_up() = 0;
    virtual void finish_check() = 0;
    virtual void touched_by(Touchable& other) = 0;
    // For a moment, as somebody does who has struck something hard
    virtual void stop_shortly() = 0;
};

class Hits {
public:
    // For the check in the next step. Those for whom there is no room are left out.
    void add_striker(Touchable& who) {
        if (strikers_.size() < 32) strikers_.push_back(&who);
    }
    void add_target(Touchable& who) {
        if (targets_.size() < 64) targets_.push_back(&who);
    }
    void clear() {
        strikers_.clear();
        targets_.clear();
    }

    void check();

private:
    std::vector<Touchable*> strikers_;
    std::vector<Touchable*> targets_;
};

// Between two boxes that touch, moved by chance; in 1/256 pixels
int x_between(const Area& one, const Area& other, engine::Random& random);
int y_between(const Area& one, const Area& other, engine::Random& random);

}  // namespace game
