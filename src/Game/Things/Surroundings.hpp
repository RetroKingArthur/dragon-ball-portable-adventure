#pragma once
// What everything in a level has around it.
#include "Game/Levels/LevelState.hpp"
#include "Game/Levels/Camera.hpp"
#include "Game/Levels/LevelMap.hpp"
#include "Game/Screens/Stage.hpp"
#include "Game/Things/Body.hpp"
#include "Game/Things/Pictures/ThingPictures.hpp"
#include "Game/Things/ThingState.hpp"

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace game {

enum class PlacedKind : std::uint16_t;
enum class StatusSign : std::uint8_t { alert, go_left, go_right, clear };
class Ground;
class Level;
class PlacedThings;
class RockCrushing;
class Thing;
class ThingData;
struct PlacedState;
struct PlayerState;

class Surroundings {
public:
    Surroundings() = default;
    Surroundings(const Surroundings&) = delete;
    Surroundings& operator=(const Surroundings&) = delete;
    virtual ~Surroundings() = default;

    virtual LevelState& level() = 0;
    virtual const ThingData& data() const = 0;
    virtual const ScreenTools& tools() const = 0;
    virtual Save& save() = 0;
    virtual RockCrushing* rock_crushing() = 0;  // nullptr if that small game does not run

    // The level itself, with its layers and limits, and what makes the things in it
    virtual Level& whole_level() = 0;
    virtual PlacedThings& placed_things() = 0;
    // For who does not run as a part of the level itself
    virtual void change_level(const std::function<void(Level&)>& change) = 0;
    virtual std::uint16_t& level_speed() = 0;  // of a level that moves by itself, in pixels for each step

    // It follows the player. In 1/256 pixels
    virtual void look_at(Body::Pair place) = 0;
    // What a scene has shifted it
    virtual void wear_off_camera_shift() = 0;
    virtual Point& camera_shift() = 0;  // in pixels
    // Where the picture of the level begins now, in pixels
    virtual Body::Pair camera() const = 0;
    // The same while it is shaken
    Body::Pair corner() { return {camera().x - level().shake_x, camera().y - level().shake_y}; }
    // On the screen or not far from it. What is not goes away.
    bool is_near(Body::Pair place);
    // The same, `space` is the part of the level that counts
    static bool is_inside(Body::Pair place, const Area& space);
    virtual Area window() const = 0;  // around the camera
    // Some levels go round
    int go_round(int x) { return x & level().place_mask; }
    virtual int width() const = 0;  // of the level, in pixels
    virtual int height() const = 0;
    virtual int bottom() const = 0;  // who is below has fallen out of it

    bool everybody_stops() { return level().flags.everybody_stops; }
    // Only what belongs to a scene goes on
    bool most_stop() { return level().flags.most_stop; }
    // The level is not shown, or not any more
    bool shows_nothing() { return level().flags.shows_nothing; }
    bool is_over() { return level().flags.is_over; }
    // Others have used the room of the pictures, they have to be loaded again
    bool pictures_were_lost() { return level().flags.pictures_were_lost; }

    // Something more is there from now on
    virtual void add(std::unique_ptr<Screen> thing) = 0;
    // Its numbers, or nullptr if there was no room for it. They are there until it goes.
    virtual ThingState* make(std::unique_ptr<Thing> thing) = 0;
    // Something as in the list of a level. nullptr if it did not come
    virtual PlacedState* place(const ThingPlace& what) = 0;
    // It can come again, or was found once and for all
    virtual void forget(const ThingPlace& place) = 0;
    virtual void was_found(const ThingPlace& place) = 0;
    // The one that `place` has made has gone
    virtual void has_gone(const PlacedState& thing) = 0;
    // How many of each group of enemies were beaten; closed fights wait for that
    virtual std::array<std::uint16_t, 3> beaten() const = 0;
    virtual void count_beaten(int group, int more = 1) = 0;
    virtual void forget_beaten(int group) = 0;
    virtual void show_boss(PlacedState& boss) = 0;  // his health

    // Others
    virtual PlayerState& player() = 0;
    virtual std::uint16_t buttons() const = 0;  // that are held now, see Actions::bits
    // Somebody else than the one with the buttons moves him: they are held, or have just been pressed, in this step
    virtual void press(std::uint16_t held) = 0;
    virtual void press_shortly(std::uint16_t pressed) = 0;
    // He can do nothing any more, and leaves the level there. False if he is busy.
    virtual bool pose_player(int pose, int entrance) = 0;
    // If no other level follows
    virtual void cheer_if_done() = 0;
    virtual void call_cloud() = 0;
    virtual void leave_cloud() = 0;
    // See PlayerPains::hold
    virtual bool hold_player(ThingState& grip, const std::vector<int>& times) = 0;
    // The same by the player
    virtual void hold_enemy(ThingState& enemy, ThingState& grip, const std::vector<int>& times) = 0;
    virtual bool is_player_dizzy() = 0;
    virtual bool is_player_on_foot() = 0;
    // The devil's ray holds whom it has hit
    virtual void ray_has_hit(ThingState& ray, ThingState& who) = 0;
    virtual bool is_flung(const ThingState& enemy) = 0;
    virtual ThingState* find(ThingName name) = 0;  // nullptr for nobody
    virtual ThingName name_of(const ThingState& thing) = 0;
    virtual ThingName nearest_enemy() = 0;  // to the player
    virtual bool is_usual_enemy(const PlacedState& thing) = 0;  // and no boss

    // Notes what the body touches; what is solid and belongs to `maker` does not count
    virtual void touch(Body& body, std::uint32_t maker) = 0;
    // The same for a thing, whose kind says how far it may go
    virtual void touch(ThingState& thing) = 0;
    virtual Area space_for(const ThingState& thing) = 0;
    // To ask about floors and walls around it
    virtual Ground& ground_around(const ThingState& thing) = 0;
    virtual void add_solid(const ThingState& thing) = 0;  // as a wall, in the next step
    virtual void add_to_hits(const ThingState& thing) = 0;

    // Pictures and colours, and what they need
    virtual ThingPictures& pictures() = 0;

    // Its place on the screen is set. `piece_by_piece`: only those pieces that are on the screen
    virtual void show(ThingSprite& sprite, bool piece_by_piece) = 0;

    // What the player sees at the edges, and numbers beside a thing. `from` it, in pixels
    virtual void show_hit(const ThingState& thing, Body::Pair from, int health, bool short_time) = 0;
    virtual void show_won(const ThingState& thing, Body::Pair from, int points, bool in_front) = 0;
    virtual void show_sign(StatusSign sign) = 0;
    virtual bool shows_hits() = 0;
    virtual void count_hits(const PlacedState& enemy) = 0;
    virtual void shine_energy() = 0;  // he has got some
    virtual void draw_status_again() = 0;
    virtual void remove_status() = 0;
    virtual void show_new_face() = 0;  // another character plays
    // He has found something that does it, and shows that
    virtual void make_player_stronger(PlacedKind by) = 0;

    virtual bool is_shown() = 0;  // the picture is neither black nor on its way there
    virtual void fade_to_black() = 0;  // slowly
    // The level goes with everybody in it
    virtual void leave_level() = 0;
    // The same, and what was lost is shown
    virtual void show_game_over() = 0;
    virtual void open_menu() = 0;  // with what he has found
    // With the pictures of the level. `then`: what follows, usually the level goes on
    virtual void begin_scene(int number, int then) = 0;
    void begin_scene(int number) {
        constexpr int nothing = 12;
        begin_scene(number, nothing);
    }
    virtual void shake(int strength) = 0;
    virtual void flash() = 0;
    virtual void flash(const char* name) = 0;  // another one than the usual
    virtual void stop(int steps) = 0;          // everybody
    virtual void slow(int steps) = 0;          // the same, at half the speed
    virtual void stop_then_slow() = 0;  // everybody, when a boss is beaten
    virtual bool is_paused() const = 0;  // the player looks at a menu
    // 0: silence. Unless this kind of game has no music
    void play_music(int song);
    // Unless something more important is heard, or this kind of game has no such sounds
    void play(int sound);
};

}  // namespace game
