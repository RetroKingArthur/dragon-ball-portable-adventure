#pragma once
// What a level or a small game shows at the edges of the screen, and the numbers that rise beside things.
#include "Game/Status/BossBar.hpp"
#include "Game/Status/Course.hpp"
#include "Game/Status/RisingPoints.hpp"
#include "Game/Status/StatusDisplay.hpp"
#include "Game/SmallGames/NumberDisplay.hpp"
#include "Engine/Core/Timing/TaskList.hpp"
#include "Game/Things/Surroundings.hpp"

#include <map>
#include <memory>

namespace game {

struct Parts;

class StatusParts {
public:
    explicit StatusParts(Parts& parts) : parts_(parts), course_(parts) {}

    void create();
    void create_points();
    // Nothing happens if there is none
    void remove();
    // For the start of the game
    void forget();
    // For RunningScreens
    void task_has_ended(engine::TaskId task);

    void draw_later();  // all of it, with the next picture
    void load_colours();  // those of the signs, with the next picture
    void load_sprites();
    void show_new_face();

    void show_boss(const PlacedState& boss);
    void count_hits(const PlacedState& enemy);
    void show_sign(StatusSign sign);
    void shine_energy();
    bool shows_hits() const;
    // `from` the thing, in pixels
    void show_hit(const ThingState& thing, Body::Pair from, int health, bool short_time);
    void show_won(const ThingState& thing, Body::Pair from, int points, bool in_front);

private:
    // A screen that may have ended by now
    template <class Kind>
    struct Current {
        Kind* screen = nullptr;
        engine::TaskId task = engine::TaskId::none;
        int number = 0;

        void start(Parts& parts, std::unique_ptr<Kind> made);
        Kind* get(const Parts& parts) const;
    };

    // What it shows of the level and of those who are in it
    class RunningCourse final : public LevelCourse {
    public:
        explicit RunningCourse(Parts& parts) : parts_(parts) {}
        int steps() const override;
        int difficulty() const override;
        bool in_story() const override;
        bool is_small_fry() const override;
        bool gives_lives() const override;
        bool has_music() const override;
        bool has_effects() const override;
        bool stands_still() const override;
        bool shows_nothing() const override;
        bool paused() const override;
        bool was_introduced() const override;
        void begin_introduction() override;
        void keep_waiting() override;
        void end_introduction() override;
        bool has_clock() const override;
        int seconds() const override;
        bool clock_ends_it() const override;
        void time_is_up() override;
        Player player() const override;
        Condition condition(Somebody who) const override;
        void draw_in_blank(Part part) override;

    private:
        Parts& parts_;
    };

    Signs* signs() const;
    void draw_part(LevelCourse::Part part);
    void draw();

    Parts& parts_;
    RunningCourse course_;
    BossBars bars_;
    std::map<const BossBar*, engine::TaskId> tasks_of_bars_;
    engine::TaskId task_ = engine::TaskId::none;
    Current<StatusDisplay> of_level_;
    Current<NumberDisplay> of_small_game_;
    Current<RisingPoints> points_;
};

}  // namespace game
