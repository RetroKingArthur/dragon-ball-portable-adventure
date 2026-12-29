#pragma once
// The two small games in their levels.
#include "Engine/Core/Timing/TaskList.hpp"
#include "Game/SmallGames/Arena.hpp"
#include "Game/SmallGames/NumberDisplay.hpp"
#include "Game/Things/ThingState.hpp"

#include <functional>
#include <memory>

namespace game {

struct Parts;
class CatchKorin;
class RockCrushing;

enum class SmallGameKind : std::uint8_t { catch_korin, rock_crushing };

class Arenas {
public:
    explicit Arenas(Parts& parts) : korin_(parts), rocks_(parts), parts_(parts) {}

    void start(SmallGameKind kind, std::function<void()> next);
    // What the small game that runs shows at the edges of the screen; nullptr if none runs
    std::unique_ptr<NumberDisplay> make_numbers();
    // nullptr if they do not run
    CatchKorin* catch_korin() const;
    RockCrushing* rock_crushing() const;

    void forget() { korin_.task = rocks_.task = engine::TaskId::none; }

private:
    template <class Base>
    class InLevel : public Base {
    public:
        InLevel(Parts& parts, SmallGameKind kind, int level) : parts_(parts), kind_(kind), level_(level) {}
        void open() override;
        bool loading() const override;
        bool counting_in() const override;
        void set_counting_in(bool on) override;
        void free_level() override;
        void close() override;
        int steps() const override;
        int camera_x() const override;
        int camera_y() const override;
        void hold_sky() override;
        int sky_x() const override;
        void scroll_sky(int x, int y) override;
        void stop_player() override;
        void let_nothing_hit_player() override;
        int player_order() const override;
        void set_player_order(int order) override;
        void flash() override;
        void remove_numbers() override;

        engine::TaskId task = engine::TaskId::none;

    protected:
        void set_mode(bool on);
        Parts& parts_;

    private:
        SmallGameKind kind_;
        int level_;
    };

    class WithKorin final : public InLevel<KorinArena> {
    public:
        explicit WithKorin(Parts& parts) : InLevel(parts, SmallGameKind::catch_korin, 0x3f) {}
        void put_korin(int strength) override;
        void let_korin_go() override;
        bool korin_was_caught() const override;
        void make_korin_stronger() override;
        void stop_korin() override;
        bool korin_has_stopped() const override;

    private:
        enum Flags : std::uint32_t { waits = 0x1, is_caught = 0x4, shall_stop = 0x40, has_stopped = 0x80 };
        std::uint32_t& flags() const;
        ThingName korin_ = ThingName::nobody;
    };

    class WithRocks final : public InLevel<RockArena> {
    public:
        explicit WithRocks(Parts& parts) : InLevel(parts, SmallGameKind::rock_crushing, 0x3e) {}
        Thing drop_boulder(int x, int y) override;
        void drop_stone(int x, int y, bool is_faster) override;
        bool has_gone(Thing boulder) const override;
        void set_order(Thing boulder, int order) override;
    };

    WithKorin korin_;
    WithRocks rocks_;
    Parts& parts_;
    // The last one of each. It runs as long as the mode of the level says so
    CatchKorin* catch_korin_ = nullptr;
    RockCrushing* rock_crushing_ = nullptr;
};

}  // namespace game
