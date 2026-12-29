#pragma once
// What comes between the logos and the title: pictures in time with the music, Flying Nimbus, and the seven Dragon Balls. A button ends it.
#include "Engine/Renderer/Sprites/Sprite.hpp"
#include "Game/Screens/Stage.hpp"

#include <array>
#include <memory>
#include <vector>

namespace game {

// What the opening and the figures that move in it share: the time, and the list of moments at which something happens
struct OpeningClock {
    std::vector<int> moments;
    std::size_t next = 0;  // the moment that everything waits for
    int time = 0;

    bool reached() const { return time >= moments[next]; }
    int left() const { return moments[next] - time; }
    // True once, when the next moment has come
    bool take() {
        if (!reached()) return false;
        ++next;
        return true;
    }
};

class Opening final : public Screen {
public:
    explicit Opening(const ScreenTools& tools);

    bool step(const Input& input) override;

    // After a button: how far the end is
    struct Skipping {
        bool can_begin = false;  // no other fade runs
        bool white = false;      // it has begun
        bool over = false;
    };

private:
    // One thing after the other, each in a step of its own
    struct Cue {
        enum class When : std::uint8_t { now, at_moment, when_dark, after_fade, after_circle };
        enum class Stops : std::uint8_t { never, at_button, when_white };  // it does not happen any more
        When when;
        Stops stops;
        void (*act)(Opening& opening);
    };
    static const std::vector<Cue>& cues();  // these after each other:
    static std::vector<Cue> pairs();
    static std::vector<Cue> lone_ones();
    static std::vector<Cue> name_with_nimbus();
    static std::vector<Cue> both_sides();
    static std::vector<Cue> dragon_balls();

    struct Entry {
        std::string picture;
        int background;
        int priority;
        int from_row;  // of the picture's colours
        int to_row;
        int rows;
        bool mirrored;
        int x;
        int y;
        int comes_from;  // from the side, for some
        int comes_to;
    };
    static constexpr std::size_t balls = 7;

    void set_up();
    void load_sprites(const engine::Json& list);
    void follow_cues();
    bool is_due(const Cue& cue);
    void note_fades();

    engine::Picture load(std::size_t number) const;
    void show(std::size_t number);
    void show_loaded(std::size_t number, const engine::Picture& picture);
    void turn(bool on, std::initializer_list<std::size_t> pictures);
    void load_piece_of_next();
    void clear_background_of(std::size_t number) { tools_.display.clear_map(pictures_[number].background); }
    void fade(engine::Display::Shade shade, bool in, int layers, int steps);
    void fade_in_until_next();
    void fade_out_until_next();
    void slide_in(std::size_t first);

    const ScreenTools& tools_;
    std::shared_ptr<OpeningClock> clock_ = std::make_shared<OpeningClock>();
    std::shared_ptr<Skipping> skipping_ = std::make_shared<Skipping>();
    std::shared_ptr<bool> circle_bursts_ = std::make_shared<bool>(false);
    std::vector<Entry> pictures_;
    engine::Sprite cloud_;
    engine::Sprite trail_;
    std::array<engine::Sprite, balls> balls_;
    engine::Picture prepared_;  // is copied in pieces while another one is seen
    std::size_t pieces_ = 0;

    std::unique_ptr<Companion> fade_;
    enum class Fading : std::uint8_t { no, yes, just_ended } fading_ = Fading::no;
    // They end in the opposite order
    std::unique_ptr<Companion> skip_;
    std::unique_ptr<Companion> circle_;
    std::array<std::unique_ptr<Companion>, 2> slides_;  // the second one of the two is first
    std::unique_ptr<Companion> nimbus_;

    std::size_t cue_ = 0;
    enum class State : std::uint8_t { start, runs, end } state_ = State::start;
};

}  // namespace game
