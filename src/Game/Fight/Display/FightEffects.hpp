#pragma once
// What flashes up in a fight: hits, dust, lights of the great attacks, words, and the numbers of hits in a row.
#include "Game/Fight/Display/FightCamera.hpp"

#include <array>

namespace game {

class FightEffects final : public Screen {
public:
    struct Look {
        bool see_through = false;
        bool mirrored = false;
        bool upside_down = false;
    };
    // Those who have a place of their own for one lasting effect. The sign says "Fight", "K.O." and so on.
    enum class Owner : std::uint8_t { first_fighter, second_fighter, sign };

    FightEffects(const ScreenTools& tools, const FightData& data, const FightSight& sight, const FightCamera& camera);

    void begin() override;
    bool step(const Input& input) override;

    // Plays once. Nothing happens when there are too many already. `kind`: see tables/fights/effects.json
    void add(int kind, Look look, FightCamera::Place place);
    // Is there for one step; when it is asked for again in the next one, it goes on
    void show_for(Owner owner, int kind, Look look, FightCamera::Place place);
    void begin_anew(Owner owner) { of(owner).last_kind = none; }

    void forget_hits();
    // How much room of the sprites' tiles was used in the last step
    int used_room() const { return used_room_; }

private:
    static constexpr int none = -1;
    struct Effect {
        int kind = 0;
        int last_kind = 0;
        FightCamera::Place place;
        int age = 0;  // in 1/256 steps
        int speed = 0;
        engine::Sprite sprite;
    };
    struct HitNumber {
        engine::Sprite word;
        engine::Sprite ones;
        engine::Sprite tens;
        bool has_tens = false;
        int shown = 1;
        int left = 0;
    };

    Effect& of(Owner owner) { return effects_[effects_.size() - 1 - static_cast<std::size_t>(owner)]; }
    void start(Effect& effect, int kind) const;
    std::uint32_t take_room(int size);
    void step_number(int side);
    void show_new_number(HitNumber& number, int hits);
    void show_old_number(HitNumber& number);
    // False when there is no room left for any more
    bool step_effect(Effect& effect);

    static constexpr int once_only = 17;
    const ScreenTools& tools_;
    const FightData& data_;
    const FightSight& sight_;
    const FightCamera& camera_;
    std::array<Effect, once_only + 3> effects_;
    std::array<HitNumber, 2> numbers_;
    bool words_ready_ = false;
    int used_room_ = 0;
};

// The colours of a fighter flash for a moment
class FighterFlash final : public Screen {
public:
    FighterFlash(const ScreenTools& tools, const FightData& data, const FightSight& sight, int side);
    ~FighterFlash() override;
    bool step(const Input& input) override;

private:
    void load(std::span<const engine::Colour> colours) const;

    const ScreenTools& tools_;
    const FightData& data_;
    const FightSight& sight_;
    int side_;
    int left_ = 18;
    std::array<engine::Colour, 16> own_{};
};

// A sign comes up in white
class SignFlash final : public Screen {
public:
    SignFlash(const ScreenTools& tools, FightEffects& effects) : tools_(tools), effects_(effects) {}
    bool step(const Input& input) override;

private:
    const ScreenTools& tools_;
    FightEffects& effects_;
    int steps_ = 0;
};

}  // namespace game
