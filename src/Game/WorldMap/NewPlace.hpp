#pragma once
// How the map begins in a story: it gets light, and if a level has been done, the next place falls onto the map, a path to it appears and the figure walks
// there. A button ends all this at once.
#include "Game/Screens/Stage.hpp"
#include "Game/WorldMap/MapView.hpp"

namespace game {

class NewPlace {
public:
    NewPlace(const ScreenTools& tools, const MapData& data, MapTravel& travel, MapView& view, bool is_something_new);

    // False in the last step, with the figure at its place
    bool step(const Input& input);
    // Something new was shown up to its end
    bool was_shown() const { return is_something_new_; }

private:
    enum class State : std::uint8_t { start, brighten, wait_with_name, wait, look_there, begin_fall, fall, begin_uncover, uncover, finish_uncover,
                                      begin_path, path, wait_with_path, begin_walk, walk, end };

    void change_to(State state) {
        state_ = state;
        time_ = 0;
    }
    void start();
    void brighten();
    void look_there();
    void begin_fall();
    void fall();
    void begin_uncover();
    void begin_path();
    void draw_path_further();
    void walk();
    void end();
    void draw_with_name();
    void draw_without_name();

    const ScreenTools& tools_;
    const MapData& data_;
    MapTravel& travel_;
    MapView& view_;
    State state_ = State::start;
    int time_ = 0;
    bool is_something_new_;
    bool is_known_ = false;  // the place itself; only the way to it is new
    bool can_be_skipped_ = false;
    int bounces_ = 0;
    int height_ = 0;  // in 1/256 pixel, downwards
    int speed_ = 0;
    MapView::DrawnPath path_;
    const MapWay* way_ = nullptr;
};

}  // namespace game
