#pragma once
// The edges of the screen in a level: face and health, energy, points, time and the signs. Everything looks at the level and the player by itself.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Status/BossBar.hpp"
#include "Game/Status/Course.hpp"
#include "Game/Status/Gauges.hpp"
#include "Game/Status/Signs.hpp"

#include <array>

namespace game {

class StatusDisplay final : public Screen {
public:
    StatusDisplay(const ScreenTools& tools, LevelCourse& course, BossBars& bars);

    void begin() override;
    bool step(const Input& input) override;

    Signs& signs() { return signs_; }
    // After somebody else has used the background, or its colours and the tiles of its sprites
    void draw_again();
    void load_sprites();
    void load_face();

    void count_hits(LevelCourse::Somebody who, int hits);
    void shine_energy() { energy_.shine(); }
    void start_alert();
    void show_the_way(bool left);
    // Something has to be done here before it goes on: it takes the arrow away
    void say_clear() { clear_time_ = 300; }

    void draw_part(LevelCourse::Part part);

private:
    void prepare();
    void load_colours();
    void introduce();
    void step_signs();
    void step_hits();
    void show_hits();
    void step_points();
    void step_health();
    void set_health_cells();
    void step_energy();
    void place_energy();
    void draw_face() const;
    void draw_points();
    void draw_time();
    void draw_digit(int digit, int x, int y);

    const ScreenTools& tools_;
    LevelCourse& course_;
    BossBars& bars_;
    Signs signs_;
    EnergyGauge energy_;
    std::vector<std::uint8_t> health_tiles_;
    std::array<std::vector<int>, 2> tens_place_;  // how the number of hits jumps in: to the side and up
    std::vector<int> ones_y_;

    enum class State : std::uint8_t { waiting, introducing, running };
    State state_ = State::waiting;
    int time_ = 0;
    engine::Picture face_;
    int face_row_ = 0;    // from above the screen
    int energy_row_ = 0;  // from below

    int health_ = 0;
    int health_shown_ = 0;  // follows it
    std::vector<int> health_cells_;

    std::uint32_t points_ = 0;
    std::vector<int> digits_;
    int seconds_ = 0;

    int alert_time_ = 0;
    int way_time_ = 0;
    int clear_time_ = 0;

    LevelCourse::Somebody hit_ = LevelCourse::nobody;
    int hits_ = 0;
    int hits_time_ = 0;
    int hits_wait_ = 0;  // others do not count yet

    engine::Sprite energy_sign_, ones_, tens_;
};

}  // namespace game
