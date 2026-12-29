#pragma once
// Those who come into a level for a talk and leave again. The talk says when it is their turn: `cue` counts how far it is.
#include "Game/Things/PlacedThing.hpp"

namespace game {

class Visitor : public PlacedThing {
public:
    using PlacedThing::PlacedThing;

protected:
    int cue() { return around_.level().cue; }
    // The talk is over, or was skipped: true, and he goes at once
    bool is_dismissed();
};

// Two ways: one when the talk begins, the other one later
class Walker final : public Visitor {
public:
    using Visitor::Visitor;
    bool enter() override;

private:
    void walk();
    const char* path_ = nullptr;
    const char* next_path_ = nullptr;
    int next_cue_ = 0;
};

// Launch, or whoever sits on the small cloud. Is there only while the talk lasts.
class CloudRider final : public Visitor {
public:
    using Visitor::Visitor;
    bool enter() override;

private:
    void ride();
};

// Pilaf and his two: they talk, get into their machines, and those come instead of them. The second time they come together, for the great robot.
class PilafCrew final : public Visitor {
public:
    using Visitor::Visitor;
    bool enter() override;

private:
    void pilaf_first();
    void pilaf_second();
    void shu_first();
    void shu_second();
    void mai();
    // Once the talk has gone so far: the next step of what he does
    void go_on_after(int cue, int step);
    // Gets in, and that ends in a cloud of smoke. The steps since then
    int get_in();
    void machines_come(int variant, int colour, std::uint32_t flags);
    void great_robot_comes();
};

// The old man at the pole's foot and what he stands on
class OldMan final : public Visitor {
public:
    using Visitor::Visitor;
    bool enter() override;

private:
    void talk();
};

class Platform final : public Visitor {
public:
    using Visitor::Visitor;
    bool enter() override;

private:
    void wait();
};

}  // namespace game
