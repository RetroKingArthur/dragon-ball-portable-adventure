#pragma once
// The words and signs over the picture of a level: READY, GO, how many hits. They share one place, so each takes most of the others away.
#include "Game/Screens/Stage.hpp"

#include <map>

namespace game {

enum class Sign : std::uint8_t { go = 0x1, ready = 0x2, clear = 0x4, go_on = 0x8, time_up = 0x10, hits = 0x20, alert = 0x40 };

class Signs {
public:
    explicit Signs(const ScreenTools& tools);

    void show(Sign sign);
    bool shows(Sign sign) const { return (shown_ & bit(sign)) != 0; }
    void hide_all();
    void hide_hits();
    void hide_alert();
    // It stays on the screen until the next one comes
    void forget_all() { shown_ = 0; }
    void forget(Sign sign) { shown_ &= ~bit(sign); }

    void point_left(bool left) { points_left_ = left; }

    void draw_again();
    // After somebody else has used their colours
    void load_colours(engine::Palettes::When when);

private:
    struct Look {
        engine::Picture picture;
        int column = 0;
        int row = 0;
        int first_tile = 0;
    };
    static constexpr unsigned bit(Sign sign) { return static_cast<unsigned>(sign); }
    static constexpr unsigned everything = 0x7f;
    static constexpr unsigned words = everything & ~static_cast<unsigned>(Sign::hits) & ~static_cast<unsigned>(Sign::alert);
    const Look& look_of(Sign sign) const;

    const ScreenTools& tools_;
    std::map<Sign, Look> looks_;
    Look go_left_;
    unsigned shown_ = 0;
    bool points_left_ = false;
};

}  // namespace game
