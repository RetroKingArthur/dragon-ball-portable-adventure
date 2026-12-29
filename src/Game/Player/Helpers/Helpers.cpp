#include "Game/Player/Helpers/Helpers.hpp"

#include <algorithm>

namespace game {

void PlayerHelper::take_picture(int first, engine::AnimationName animation, int palette, Has has, int in_order) {
    ThingSprite::Flags how{};
    how.priority = 2;
    how.keeps_colours = true;
    how.keeps_tiles = has == Has::only_boxes;
    me().sprite.set_up(tile(first), in_order, animation, palette, how);
}

void PlayerHelper::vanish_unseen() {
    me().sprite.tiles = ThingSprite::nowhere;
    me().vanish();
}

namespace {

class ChargeLight final : public PlayerHelper {
public:
    using PlayerHelper::PlayerHelper;
    Turn turn() const override { return Turn::last; }

    bool enter() override {
        const PlayerSheet::ChargeLightLook& look = *sheet().charge_light;
        begin_as_look();
        ThingState& it = me();
        if (look.own_colours) {
            constexpr engine::AnimationName colours{4, 16};
            constexpr int count = 6;
            around_.pictures().load_first_colours(colours, light_colours, count);
        }
        it.before.x = static_cast<int>(tile(look.tiles));
        take_picture(look.tiles, {static_cast<std::uint16_t>(look.animation), static_cast<std::uint8_t>(look.cells.front())});
        it.count = look.ends_when_sent ? 1 : 0;
        it.set_speed(look.beside.x, look.beside.y);
        it.flags.repeats = it.flags.stays_when_far = it.flags.is_still = it.flags.never_falls = true;
        it.charge = static_cast<std::int8_t>(around_.player().character);
        return true;
    }

private:
    void behave() override {
        ThingState& it = me();
        const PlayerState& by = player();
        if (it.charge != around_.player().character) return vanish_unseen();
        const PlayerSheet::ChargeLightLook& look = *sheet().charge_light;
        it.flags.looks_left = by.flags.looks_left;
        it.place = {by.place.x + it.ahead(it.speed.x) * 256, by.place.y + it.speed.y * 256};
        const bool sends = by.action == 46 || by.action == 51;
        const bool holds = by.action == 45 || by.action == 50;
        if (holds || sends) {
            it.sprite.tiles = static_cast<std::uint32_t>(it.before.x);
            it.flags.hidden = false;
            if (sends && look.ends_when_sent) return vanish_unseen();
            const int cells = by.charging / PlayerState::cell;
            it.sprite.variant = static_cast<std::uint8_t>(sends ? look.sent : look.cells.at(static_cast<std::size_t>(cells < 5 ? cells : 3)));
            if (!sends && cells == 4) brighten(look.brightens);
        } else {
            it.sprite.tiles = ThingSprite::nowhere;
            it.flags.hidden = true;
        }
        if (!by.more().charges && !sends) vanish_unseen();
    }

    void brighten(int colours) {
        constexpr engine::AnimationName bright{5, 13};
        if (colours == 0 || me().timer != 0) return;
        me().timer = 1;
        around_.pictures().load_first_colours(bright, light_colours, colours);
    }
};

}  // namespace

void begin_charge_light(Surroundings& around, PlayerState& player, const PlayerSheets& sheets) {
    if (sheets.of(player.character).charge_light) around.make(std::make_unique<ChargeLight>(around, player, sheets));
}

}  // namespace game
