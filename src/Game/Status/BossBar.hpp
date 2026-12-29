#pragma once
// The health of a boss, at the right. With several bosses there is a bar for each, and the one that changed last is seen.
#include "Game/Screens/Stage.hpp"
#include "Game/Status/Course.hpp"

#include <vector>

namespace game {

class BossBar;

// What a level shows of its bosses
class BossBars {
public:
    BossBar* seen() const { return seen_; }
    void show(BossBar* bar) { seen_ = bar; }
    void forget(const BossBar*) { seen_ = nullptr; }  // whichever it was
    // The next one that is there draws itself
    bool one_has_gone = false;

private:
    BossBar* seen_ = nullptr;
};

class BossBar final : public Screen {
public:
    // `scale`: how much of the bar a point of its health is, in 1/65536 pixel
    BossBar(const ScreenTools& tools, LevelCourse& course, BossBars& bars, LevelCourse::Somebody boss, int scale);
    ~BossBar() override { bars_.forget(this); }

    void begin() override { bars_.show(this); }
    bool step(const Input& input) override;

    void draw_frame() const;
    void draw_cells() const;

private:
    static constexpr int cell_count = 12;
    int length_of(int health) const;
    void appear();
    void follow();
    void set_cells();

    const ScreenTools& tools_;
    LevelCourse& course_;
    BossBars& bars_;
    LevelCourse::Somebody boss_;
    int scale_;
    engine::Picture frame_;
    std::vector<std::uint8_t> tiles_;
    int wait_ = 0;
    bool there_ = false;
    bool changing_ = false;
    int length_ = 0;
    int length_shown_ = 0;  // follows it
    std::vector<int> cells_ = std::vector<int>(cell_count);
};

}  // namespace game
