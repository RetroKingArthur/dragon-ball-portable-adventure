// Kintoun, which carries the player, waits below him while he jumps, and flies away when he leaves it.
#include "Game/Player/Helpers/Helpers.hpp"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace game {
namespace {

enum Look : std::uint8_t { flies = 16, trail = 17, turns_flying = 18, stops_waiting = 19, trail_when_stopping = 20, turns_when_stopping = 21 };
constexpr std::uint16_t clouds = 4;  // the animation

class Cloud final : public PlayerHelper {
public:
    using PlayerHelper::PlayerHelper;
    Turn turn() const override { return Turn::next; }

    bool enter() override {
        constexpr int first_tile = 155;
        begin_as_look();
        take_picture(first_tile, {clouds, flies});
        me().flags.is_still = me().flags.stays_when_far = me().flags.repeats = true;
        around_.make(std::make_unique<CloudTrail>(around_, me()));
        me().before.x = player().place.y + below;
        me().place.y = me().before.x;
        return true;
    }

private:
    static constexpr int below = 20 * 256;  // the player

    // As long as the C is there its numbers are kept where it had them
    int& height() { return me().before.x; }
    std::int16_t& behind() { return me().timer; }  // him, while he jumps
    enum Notes : std::uint32_t { has_followed = 0x10000000, has_waited = 0x20000000, was_heard = 0x40000000 };
    bool has(Notes note) { return (me().more_flags & note) != 0; }
    void note(Notes note, bool on) { me().more_flags = on ? me().more_flags | note : me().more_flags & ~note; }

    void behave() override {
        PlayerState& rider = player();
        ThingState& it = me();
        if (!rider.more().has_cloud) return fly_away(rider);
        it.before.y = it.place.y;
        it.place.x = rider.place.x + behind() * 256;
        if (rider.cloud_height != 0)
            wait_below(rider);
        else
            carry(rider);
        constexpr int near = 0x600;
        const int goal = height() - behind() * 64;
        it.place.y = std::abs(it.place.y - height()) < near || has(has_followed) ? goal : it.place.y + ((goal - it.place.y) >> 2);
        note(has_followed, true);
        if (!rider.more().cloud_has_no_trail) return;
        it.flags.looks_left = rider.flags.looks_left;
        if (it.sprite.variant == flies) it.sprite.variant = turns_flying;
        if (it.sprite.variant == stops_waiting) it.sprite.variant = turns_when_stopping;
    }

    void fly_away(PlayerState& rider) {
        constexpr int above_screen = -32;
        me().place.x += 0x400;
        me().place.y -= 0x180;
        if (me().sprite.y < above_screen || rider.more().cloud_flies_off || !around_.shows_nothing()) me().vanish();
    }

    void wait_below(PlayerState& rider) {
        constexpr int appears = 218, farthest = -248, falls_back = 8, first_hurt = 65, last_hurt = 73;
        if (rider.flags.guards && rider.action >= first_hurt && rider.action <= last_hurt) {
            height() = rider.cloud_height + below;
            behind() = static_cast<std::int16_t>(behind() >> 1);
        } else {
            if (rider.contact.ground)
                height() += std::exchange(rider.cloud_dip, std::int16_t{0}) * 256;
            else
                height() += rider.cloud_speed_before;
            const bool comes_back = rider.speed.y > 0 && rider.cloud_height - rider.cloud_feet < 0x1500;
            behind() = static_cast<std::int16_t>(comes_back ? behind() - (behind() >> 2) : std::max(behind() - falls_back, farthest));
            if (!has(was_heard)) {
                note(was_heard, true);
                around_.play(appears);
            }
        }
        note(has_waited, true);
    }

    void carry(PlayerState& rider) {
        ThingState& it = me();
        note(was_heard, false);
        if ((it.sprite.variant == stops_waiting || it.sprite.variant == turns_when_stopping) && it.flags.ended) it.sprite.variant = flies;
        if (has(has_waited)) {
            it.sprite.variant = stops_waiting;
            note(has_waited, false);
        }
        behind() = static_cast<std::int16_t>(behind() >> 1);
        height() = rider.place.y + below;
    }
};

}  // namespace

bool CloudTrail::enter() {
    constexpr int first_tile = 179, colours = 2, in_order = 9;
    begin_as_shot();
    ThingState& it = me();
    ThingSprite::Flags how{};
    how.priority = 2;
    how.keeps_colours = true;
    it.sprite.set_up(ThingSprite::first_tile + first_tile * 32, in_order, {clouds, trail}, colours, how);
    it.kind = ThingState::Kind::look;
    it.gravity = 64;
    it.fastest_fall = 0x680;
    it.flags.goes_through = it.flags.stays_when_far = it.flags.never_falls = it.flags.repeats = it.flags.no_hits = it.flags.is_still = true;
    for (std::size_t i = 0; i < heights_.size(); ++i) heights_[i] = it.place.y;
    return true;
}

void CloudTrail::behave() {
    const ThingState* const cloud = owner();
    auto* const rider = cloud == nullptr ? nullptr : static_cast<PlayerState*>(around_.find(cloud->owner));
    if (rider == nullptr || rider->more().cloud_has_no_trail) return me().vanish();
    me().sprite.variant = cloud->sprite.variant == stops_waiting ? trail_when_stopping : trail;
}

// Each piece goes where the one in front of it was, but not farther from it than a pixel
void CloudTrail::draw() {
    constexpr int apart = 32 * 256, nearest = 40 * 256, pixel = 256;
    const ThingState* const cloud = owner();
    if (cloud == nullptr || me().flags.hidden) return;
    animate();
    int in_front = cloud->place.y;
    int it_was = cloud->before.y;
    int x = cloud->place.x - nearest;
    for (int& height : heights_) {
        const int now = in_front == it_was ? it_was : in_front > it_was ? in_front - pixel : in_front + pixel;
        it_was = height;
        in_front = height = now;
        show_at({x, now});
        x -= apart;
    }
}

void begin_cloud(Surroundings& around, PlayerState& player, const PlayerSheets& sheets) { around.make(std::make_unique<Cloud>(around, player, sheets)); }

}  // namespace game
