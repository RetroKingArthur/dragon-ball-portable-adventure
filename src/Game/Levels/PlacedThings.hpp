#pragma once
// Makes what stands in a level when the camera comes near, and remembers what was made: it does not come a second time.
#include "Game/Levels/Level.hpp"

#include <array>
#include <vector>

namespace game {

class ThingMaker {
public:
    virtual ~ThingMaker() = default;
    // False if it does not come
    virtual bool make(const ThingPlace& place) = 0;
    // Things that can be found only once, by their numbers
    virtual bool was_found(int find) const = 0;
    virtual void forget_beaten() = 0;
};

class PlacedThings {
public:
    PlacedThings(Level& level, ThingMaker& maker) : level_(level), maker_(maker) {}

    // Inside of this things are made. Its place is `around`, a point of the level, and from there `x`, `y`.
    struct Window {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
    };
    void start(Point around, Window window);
    void make_always_there();
    void make_in_window();
    // The window goes where the camera is now
    void follow_camera();

    void clear_window() {
        window_ = {};
        corner_ = {};
        column_ = row_ = 0;
    }

    // Until it goes on nothing is made
    void stop() { stopped_ = true; }
    void go_on() { stopped_ = false; }
    // If it was stopped: the window is there from now on
    void go_on_at(Point around);

    // It can come again
    void forget(int list, int id);
    void forget_all();
    // The level is over. What it remembers for longer stays.
    void close();
    void reset();

    struct Made {
        int serial = 0;  // never used twice
        int level = 0;
        int id = 0;
        int number = 0;  // among the things of that level
    };
    static constexpr int lists = 4;
    const std::vector<Made>& made(int list) const { return made_[static_cast<std::size_t>(list)]; }
    bool stopped() const { return stopped_; }
    bool closed() const { return closed_; }
    const Window& window() const { return window_; }
    Point corner() const { return corner_; }  // of the window in the level
    int column() const { return column_; }    // the same in blocks
    int row() const { return row_; }

private:
    void put_window(Point around);
    void make(const ThingPlace& place);
    void make_column(int column);
    void make_row(int row);
    int columns() const;
    int rows() const;

    Level& level_;
    ThingMaker& maker_;
    std::array<std::vector<Made>, lists> made_;
    int serial_ = 0;
    bool stopped_ = false;
    bool closed_ = false;
    Window window_;
    Point corner_;
    int column_ = 0;
    int row_ = 0;
};

}  // namespace game
