// The long beams that some send instead of a wave.
#include "Game/Player/Moves/Kinds.hpp"

#include <algorithm>

namespace game {
namespace {

class Beam final : public PlayerMove {
public:
    using PlayerMove::PlayerMove;
    void begin() override {
        PlayerMove::begin();
        PlayerState& it = me();
        it.speed.y = std::max<std::int16_t>(it.speed.y, 0);
        it.count = static_cast<std::int16_t>(player_.take_charge());
        const auto charge = static_cast<std::size_t>(std::clamp<int>(it.count, 0, 3));
        it.timer = static_cast<std::int16_t>(element_in_plan("steps_by_charge", charge));
        if (it.contact.ground && !it.more().has_cloud) player_.dust(0, it.bottom - 3);
        if (!it.more().rides_cloud) look(raises_hand + floating);
        if (const int sound = element_in_plan("sounds_by_charge", charge); sound != 0) player_.play(sound);
    }
    void step() override {
        constexpr int sinks = 2, fastest = 64;
        PlayerState& it = me();
        if (!it.more().rides_cloud) it.speed.y = static_cast<std::int16_t>(std::min(it.speed.y + sinks, fastest));
        stay_on_ground();
        switch (action()) {
            case raises_hand:
            case raises_hand + floating:
                player_.slow_down_fast();
                if (it.flags.ended) send();
                return;
            case holds:
            case holds + floating:
                if (--it.timer == 0) {
                    it.speed.x = 0;
                    show(lowers_hand);
                    it.flags.repeats = false;
                }
                if (it.count > 1 && it.contact.ground && !it.more().has_cloud && (it.timer & 15) == 0) player_.dust(0, it.bottom - 3);
                return;
            case lowers_hand:
            case lowers_hand + floating:
                if (!it.flags.ended) return;
                it.more().sends = false;
                it.flags.guards = false;
                return stand();
            default: return;
        }
    }

private:
    enum : std::int16_t { raises_hand = 46, holds = 47, lowers_hand = 48, floating = 5 };
    void show(int action) { look(me().more().rides_cloud ? action : action + floating); }
    void send() {
        PlayerState& it = me();
        show(holds);
        it.flags.repeats = true;
        const Body::Pair from{element_in_plan("shot_from", 0), element_in_plan("shot_from", 1)};
        powers().send_beam(plan().more["shot"].text() == "wide", from, it.count);
        // The strong ones push him back
        if (it.count > 1) it.speed.x = static_cast<std::int16_t>(it.ahead(it.count > 2 ? -64 : -32));
        it.sprite.speed = 16;
    }
};

constexpr MoveKind kinds[]{{"beam", make_move<Beam>}};

}  // namespace

MakesMove wave_move(const std::string& kind) { return kind_in(kinds, kind); }

}  // namespace game
