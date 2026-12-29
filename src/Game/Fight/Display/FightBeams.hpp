#pragma once
// The beams of energy in a fight. There is one background for them, so two of them take turns.
#include "Game/Fight/Display/FightCamera.hpp"

namespace game {

class FightBeams final : public Screen {
public:
    struct Beam {
        int kind = 0;
        int age = 0;    // in steps; whoever fires it counts
        int angle = 0;  // see Engine/Core/Maths/Sine.hpp
        FightCamera::Place from;  // from the place of the fighter, in pixels
        int side = 0;
    };
    // Kinds that are asked for by name
    static constexpr int light_from_above = 21;
    static constexpr int most = 2;

    FightBeams(const ScreenTools& tools, const FightData& data, const FightSight& sight, FightCamera& camera);

    void begin() override;
    bool step(const Input& input) override;

    // They are there for one step: everyone who fires adds his again
    void add(const Beam& beam) { beams_.push_back(beam); }
    void forget() { beams_.clear(); }
    int count() const { return static_cast<int>(beams_.size()); }

private:
    FightCamera::Place place_of(const Beam& beam) const;
    void show(const Beam& beam);
    void show_light(const Beam& beam);
    void show_map(int rows = BeamMap::side);
    const BeamPhase* phase_of(const BeamKind& kind, const Beam& beam) const;
    int start_of(const BeamKind& kind, const Beam& beam) const;

    const ScreenTools& tools_;
    const FightData& data_;
    const FightSight& sight_;
    FightCamera& camera_;
    std::vector<Beam> beams_;
    BeamMap map_;
    const engine::ByteTiles* picture_ = nullptr;
    int steps_ = 0;  // since there are beams again
};

}  // namespace game
