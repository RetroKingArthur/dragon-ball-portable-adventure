#pragma once
// A picture on one of the backgrounds: it comes, stays until its time in the scene is over, and goes. Used by the scenes and by some menus.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Display/Display.hpp"
#include "Game/Screens/Screen.hpp"

#include <string>

namespace game {

class ScenePicture final : public Screen {
public:
    enum class Status : std::uint8_t { gone, moving, shown };

    // The scene that the picture belongs to
    class Scene {
    public:
        virtual ~Scene() = default;
        virtual int time() const = 0;
        virtual bool skipped() const = 0;
        virtual void picture_is(Status status) = 0;
    };

    enum class Way : std::uint8_t {
        at_once,
        shade,  // out of black or white, and back
        mix,    // with what is behind it
        // The same, but the picture appears or disappears line by line
        lines_up,
        lines_down,  // only for going
        slide_right,
        slide_left,
        slide_down,
        slide_up,
    };
    struct Move {
        Way way = Way::at_once;
        int from = 0;  // slides: the place of the picture; coming with `shade`: 0 is black
        int to = 0;    // slides: the place; else how strong the effect is at the end, in sixteenths
        int speed = 0;  // for each step, in 1/256 of a pixel or of a sixteenth
    };

    struct Look {
        std::string picture;
        int background = 0;
        engine::Display::Place place;
        int columns = 0;  // how much of the picture, in tiles
        int rows = 0;
        bool mirrored = false;
        Move coming;
        Move going;
        int effect_layers = 0;       // what `shade` and `mix` change: the background, and maybe others with it
        bool keeps_effects = false;  // what other pictures have set goes on
        int end = 0;                 // time in the scene when it is to be gone
        bool hides_background = false;  // after it
    };

    ScenePicture(const engine::Assets& assets, engine::Display& display, std::unique_ptr<Scene> scene, Look look);

    bool step(const Input& input) override;

    // How much of a picture and of what is behind it is seen, from 0: only the picture
    static engine::Display::Mix mix(int sixteenths);

private:
    enum class State { start, load, coming, shown, going, end };

    void show_picture();
    void begin_coming();
    void begin_going();
    bool come();
    bool go();
    void slide_to(Way way, int place);
    bool slide(const Move& move, int now, int along);
    void show_bands(int border, int above, int below, int change);
    int going_begins() const;

    const engine::Assets& assets_;
    engine::Display& display_;
    std::unique_ptr<Scene> scene_;
    Look look_;
    State state_ = State::start;
    int value_ = 0;  // what coming and going change, in 1/256
};

}  // namespace game
