#pragma once
// Plays the scenes of the story, each by its number, and goes on with what comes after them.
#include <cstdint>
#include <functional>
#include <memory>

namespace game {

struct Parts;
class Screen;

// What comes after a scene; the numbers are those in the converted lists
enum class SceneThen : std::uint8_t { title_from_black = 0, title_from_white = 1, level = 3, opening = 4, nothing = 12 };

class ScenePlayer {
public:
    explicit ScenePlayer(Parts& parts) : parts_(parts) {}

    void start(int scene, SceneThen then = SceneThen::nothing);
    // Ends everything else
    void start_opening();
    // It begins when the screen that runs now has ended, with the same clock
    void go_on_in(int scene);

private:
    // Of a scene that waits for its end
    struct Course {
        static constexpr std::uint32_t all_tiles = 0x10000;  // of sprites, in the memory for pictures
        int running = 0;                                     // screens that belong to it
        int clock = 0;
        std::uint32_t free_tiles = all_tiles;  // where the first ones are
    };
    class Clock;
    class Host;

    void go_on_with(SceneThen then);
    // False if there is none with this number
    bool start_in(int scene, const std::shared_ptr<Course>& course);
    void start_story(int scene, const std::shared_ptr<Course>& course);
    void start_talk(int scene, const std::shared_ptr<Course>& course);
    // The course counts it
    void add(std::unique_ptr<Screen> screen, const std::shared_ptr<Course>& course);

    Parts& parts_;
    std::shared_ptr<Course> now_;  // of the scene that runs
};

}  // namespace game
