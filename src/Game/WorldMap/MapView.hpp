#pragma once
// What is seen of the map: the part of its pictures around the figure, and the sprites on it.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Screens/Stage.hpp"
#include "Game/WorldMap/MapData.hpp"
#include "Game/WorldMap/MapWalk.hpp"

#include <array>
#include <initializer_list>
#include <memory>
#include <optional>
#include <vector>

namespace game {

// Where the traveller is
struct MapTravel {
    int row = 0;  // of the story's progress
    int place = 0;
    std::optional<int> to_place;  // where the figure goes, or the place that is shown as a new one
    int choice = 0;               // of the goals at the place
    MapWalk figure;
};

class MapView {
public:
    MapView(const ScreenTools& tools, const MapData& data, const MapTravel& travel);
    ~MapView();
    MapView(const MapView&) = delete;
    MapView& operator=(const MapView&) = delete;

    // White, without pictures
    void set_up_screen();
    void load_pictures();
    const std::vector<engine::Colour>& colours() const { return land_.colours; }
    // All of them are loaded in two steps
    void load_sprites(int half);

    // The place that is in the middle of the screen, as long as the map does not end there
    void look_at(MapPoint middle);
    void look_at_figure() { look_at(travel_.figure.at()); }
    MapPoint middle() const;
    void look_around(int right, int down);
    void stop_at_edges();
    // The backgrounds follow
    void scroll();

    // Of the place, or of the choice
    void set_name(engine::AnimationName name);
    void let_figure_walk(bool mirrored);
    void let_figure_stand();
    void start_arrows();

    // The sprites of this step. Those named first are in front of others with the same order.
    enum class Part : std::uint8_t { next_place, name, places, marks, arrows, path, figure, unknown_place, fallen_place };
    void draw(std::initializer_list<Part> parts);

    // While a new place is shown
    void hide_new_path();
    void stop_hiding();
    void set_fall(int pixels) { fall_ = pixels; }
    void begin_to_uncover();
    void uncover(int steps);
    bool draw_flash();  // over the new place. True at its end
    void load_third_mark() { tools_.animator.step(sprites_[first_mark + 2]); }
    struct DrawnPath {
        const MapPath* path = nullptr;
        int first = 0;
        int last = 0;
    };
    void set_path(DrawnPath path) { drawn_path_ = path; }

private:
    enum Number : std::size_t { figure, unknown, left_arrow, right_arrow, dot, two_parts = 12, lower_part, name = 23, flash_over_place, first_mark, first_mark_frame = 28, colours_only = 30, count };
    static constexpr int backgrounds = 3;

    MapPoint scroll_now() const;
    void show(engine::Sprite& sprite, MapPoint at);
    void show_place(int number);
    void show_lower_part(int number);
    void show_places();
    void show_marks();
    void show_arrows();
    void show_path();
    void animate(engine::Sprite& sprite);
    void draw_pictures();
    void hide_closed_paths(MapPoint first_cell);
    void move_windows();

    const ScreenTools& tools_;
    const MapData& data_;
    const MapTravel& travel_;
    engine::AnimationName figure_stands_;
    engine::AnimationName figure_walks_;
    std::array<engine::Sprite, count> sprites_;
    std::vector<int> tiles_;
    engine::Picture land_;
    engine::Picture middle_;
    engine::Picture paths_;
    std::optional<MapPoint> shown_cell_;  // the first one of the pictures that is on the screen
    MapPoint scroll_;
    bool figure_is_walking_ = false;
    bool arrows_are_on_ = true;
    int arrow_steps_ = 0;
    int fall_ = 0;
    DrawnPath drawn_path_;
};

}  // namespace game
