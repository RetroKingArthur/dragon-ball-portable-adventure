#pragma once
// What everything in the level that runs has around it.
#include "Engine/Core/Timing/TaskList.hpp"
#include "Game/Things/Surroundings.hpp"
#include "Game/Things/ThingData.hpp"

namespace game {

struct Parts;
class LevelShake;

class World final : public Surroundings {
public:
    explicit World(Parts& parts);

    void begin_shakes();

    LevelState& level() override;
    const ThingData& data() const override { return data_; }
    const ScreenTools& tools() const override;
    Save& save() override;
    RockCrushing* rock_crushing() override;

    Level& whole_level() override;
    PlacedThings& placed_things() override;
    void change_level(const std::function<void(Level&)>& change) override;
    std::uint16_t& level_speed() override;
    void look_at(Body::Pair place) override;
    void wear_off_camera_shift() override;
    Point& camera_shift() override;
    Body::Pair camera() const override;
    Area window() const override;
    int width() const override;
    int height() const override;
    int bottom() const override { return height() - 128; }

    void add(std::unique_ptr<Screen> thing) override;
    ThingState* make(std::unique_ptr<Thing> thing) override;
    PlacedState* place(const ThingPlace& what) override;
    void forget(const ThingPlace& place) override;
    void was_found(const ThingPlace& place) override;
    void has_gone(const PlacedState& thing) override;
    std::array<std::uint16_t, 3> beaten() const override;
    void count_beaten(int group, int more) override;
    void forget_beaten(int group) override;
    void show_boss(PlacedState& boss) override;

    PlayerState& player() override;
    std::uint16_t buttons() const override;
    void press(std::uint16_t held) override;
    void press_shortly(std::uint16_t pressed) override;
    bool pose_player(int pose, int entrance) override;
    void cheer_if_done() override;
    void call_cloud() override;
    void leave_cloud() override;
    bool hold_player(ThingState& grip, const std::vector<int>& times) override;
    void hold_enemy(ThingState& enemy, ThingState& grip, const std::vector<int>& times) override;
    bool is_player_dizzy() override;
    bool is_player_on_foot() override;
    void ray_has_hit(ThingState& ray, ThingState& who) override;
    bool is_flung(const ThingState& enemy) override;
    ThingState* find(ThingName name) override;
    ThingName name_of(const ThingState& thing) override;
    ThingName nearest_enemy() override;
    bool is_usual_enemy(const PlacedState& thing) override;

    void touch(Body& body, std::uint32_t maker) override;
    void touch(ThingState& thing) override;
    Area space_for(const ThingState& thing) override;
    Ground& ground_around(const ThingState& thing) override;
    void add_solid(const ThingState& thing) override;
    void add_to_hits(const ThingState& thing) override;

    ThingPictures& pictures() override { return pictures_; }
    void show(ThingSprite& sprite, bool piece_by_piece) override;
    void show_hit(const ThingState& thing, Body::Pair from, int health, bool short_time) override;
    void show_won(const ThingState& thing, Body::Pair from, int points, bool in_front) override;
    void show_sign(StatusSign sign) override;
    bool shows_hits() override;
    void count_hits(const PlacedState& enemy) override;
    void shine_energy() override;
    void draw_status_again() override;
    void remove_status() override;
    void show_new_face() override;

    void make_player_stronger(PlacedKind by) override;
    bool is_shown() override;
    void fade_to_black() override;
    void leave_level() override;
    void show_game_over() override;
    void open_menu() override;
    void begin_scene(int number, int then) override;
    void shake(int strength) override;
    void flash() override { flash("usual"); }
    void flash(const char* name) override;
    void stop(int steps) override;
    void slow(int steps) override;
    void stop_then_slow() override;
    bool is_paused() const override;

private:

    class RunningShake;
    Level& level_now() const;

    Parts& parts_;
    const ThingData data_;
    ThingPictures pictures_;
    LevelShake* shake_ = nullptr;
};

}  // namespace game
