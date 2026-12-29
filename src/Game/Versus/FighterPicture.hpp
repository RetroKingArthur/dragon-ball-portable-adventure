#pragma once
// The large picture of a chosen fighter: it slides in from his side, again whenever another one is chosen.
#include "Game/Scenes/SceneFigures.hpp"
#include "Game/Screens/Stage.hpp"
#include "Game/Versus/Contestant.hpp"

namespace game {

class FighterPicture final : public Screen {
public:
    // `tiles`: for the ring above one who has died
    FighterPicture(const ScreenTools& tools, const FighterLooks& looks, Side side, const Contestant& contestant, std::uint32_t tiles)
        : tools_(tools), looks_(looks), side_(side), contestant_(contestant), tiles_(tiles) {}

    bool step(const Input& input) override;

private:
    // Nothing has an end here
    class NoClock final : public SceneClock {
    public:
        int time() const override { return 0; }
        void set_time(int) override {}
        bool skipped() const override { return false; }
    };

    int background() const { return side_ == Side::left ? 2 : 3; }
    void load();
    void load_colours();

    const ScreenTools& tools_;
    const FighterLooks& looks_;
    Side side_;
    const Contestant& contestant_;
    std::uint32_t tiles_;
    bool is_loaded_ = false;
    std::size_t shown_fighter_ = 0;
    bool shown_colours_ = false;  // the other ones; compared after each load, as in the original
    NoClock clock_;
    std::unique_ptr<Companion> ring_;
    std::unique_ptr<Companion> picture_;
};

}  // namespace game
