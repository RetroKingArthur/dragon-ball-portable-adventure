#pragma once
// The map of the world: the figure walks from place to place, and the player begins a level, a fight or a scene there.
#include "Game/Screens/Stage.hpp"
#include "Game/WorldMap/ColourPulse.hpp"
#include "Game/WorldMap/MapData.hpp"
#include "Game/WorldMap/MapView.hpp"
#include "Game/WorldMap/NewPlace.hpp"

#include <memory>
#include <optional>

namespace game {

class WorldMap final : public Screen {
public:
    // Why it opens, as it is in the saved game
    enum class Reason : std::uint8_t { nothing_done, level_done, from_menu };

    WorldMap(const ScreenTools& tools, Journey journey);
    ~WorldMap() override;

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State : std::uint8_t { note, load_pictures, load_sprites, load_more_sprites, choose_beginning, open_story, open, brighten,
                                      come_to_stand, stand, stand_quietly, begin_look, look, begin_walk, walk, arrive,
                                      open_choice, choose, close_choice, begin_leave, leave };

    void find_traveller(Reason reason);
    void find_goku(Reason reason);
    void find_krillin(Reason reason);
    void show_note(Note note);
    int place_after(int row) const;
    void go_on_from(int row, int to_row);

    void prepare(const Input& input);
    void begin_look();
    void set_off();
    void arrive();
    void open_choice();
    void close_choice();
    void turn_white();
    void prepare_walk();
    void begin_way();
    void open_free_map();
    void come_to_stand();
    void stand(const Input& input);
    void stand_quietly(const Input& input);
    bool try_to_walk(const Input& input);
    void look(const Input& input);
    void walk(const Input& input);
    void choose(const Input& input);
    void change_choice(int by);
    void leave();
    void note_level();
    void start(const MapGoal& goal);
    void draw_figure_on_map();
    void draw_with_name();

    const ScreenTools& tools_;
    MapData data_;
    MapTravel travel_;
    std::unique_ptr<MapView> view_;
    std::optional<NewPlace> new_place_;
    std::optional<ColourPulse> pulse_;
    std::shared_ptr<WaitingForNote> note_;
    const MapWay* way_ = nullptr;
    State state_ = State::load_pictures;
    int time_ = 0;
    bool shows_name_ = false;  // at once when the figure stands
    bool is_something_new_ = false;
    bool chooses_ = false;
};

}  // namespace game
