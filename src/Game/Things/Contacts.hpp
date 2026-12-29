#pragma once
// Who touches whom in a level: floors and walls, things that are as solid as a wall, and hits.
#include "Game/Levels/Ground.hpp"
#include "Game/Things/Hits.hpp"
#include "Game/Things/ThingState.hpp"

#include <map>
#include <optional>
#include <vector>

namespace game {

struct Parts;

class Contacts {
public:
    explicit Contacts(Parts& parts);

    // A level begins, and nobody is there
    void begin();
    // At the end of a step: who has hit whom, and everybody has to say again what counts in the next one
    void settle();

    // What is around this thing; what belongs to it does not count
    Ground& around(const ThingState& thing);
    Ground& around(const Body& body, ThingName maker);
    void add_solid(const ThingState& thing);
    void add_to_hits(const ThingState& thing);

    // To the player, in this step, and how far away
    ThingName nearest_enemy() const { return nearest_enemy_; }
    void forget_nearest();

private:
    static constexpr std::size_t most_solids = 32;

    // A thing whose boxes can meet those of others
    class Boxes final : public Touchable {
    public:
        Boxes(Parts& parts, ThingName name) : parts_(parts), name_(name) {}
        bool takes_part() const override { return !thing().flags.no_hits; }
        bool is_from(const Touchable& other) const override { return thing().owner == static_cast<const Boxes&>(other).name_; }
        std::optional<Area> box(Box box) const override;
        Power power(Box box) const override;
        bool guards() const override { return thing().flags.guards; }
        void use(Box box) override { thing().flags.uses_strike = box == Box::strike; }
        bool is_used_up() const override { return thing().flags.has_struck; }
        void use_up() override { thing().flags.strikes_now = true; }
        void finish_check() override;
        void touched_by(Touchable& other) override;
        void stop_shortly() override;

    private:
        ThingState& thing() const;

        Parts& parts_;
        ThingName name_;
    };

    template <class Counts>
    std::vector<Area> solids(Counts counts) const;
    void forget_hits();

    Parts& parts_;
    Ground ground_;
    std::vector<ThingName> solids_, next_solids_;  // in this step those that said so in the last one
    Hits hits_;
    std::map<ThingName, Boxes> in_hits_;  // each thing once, although it can hit and be hit
    ThingName nearest_enemy_ = ThingName::nobody;
    int nearest_distance_ = 0;
};

}  // namespace game
