#pragma once
// The level that runs, from its beginning to its end.
#include "Game/Levels/Level.hpp"
#include "Game/Levels/LevelOpening.hpp"
#include "Game/Levels/LevelStepEnd.hpp"
#include "Game/Levels/NewGame.hpp"
#include "Game/Levels/PlacedThings.hpp"
#include "Game/Saving/StoryPlace.hpp"

#include <optional>

namespace game {

struct Parts;

class RunningLevel {
public:
    explicit RunningLevel(Parts& parts);

    // For the start of the game
    void reset();
    // Its lists are empty, whoever was in them
    void forget();

    void start_game(GameKind kind);
    // The one where the player goes now, with everything that runs in it
    void begin();
    void begin_from_black();
    // A game of the story in which it begins as it did when the place was noted
    void go_on_at(const StoryPlace& place);
    // Its pictures and lists go
    void close();
    // Everything can come again
    void forget_things();

    Level& level() { return one_->level; }
    PlacedThings& things() { return one_->things; }
    void draw_later();  // with the next picture

private:

    class Maker final : public ThingMaker {
    public:
        explicit Maker(Parts& parts) : parts_(parts) {}
        bool make(const ThingPlace& place) override;
        bool was_found(int find) const override;
        void forget_beaten() override;

    private:
        Parts& parts_;
    };
    // The player as the beginning of the level needs him
    class WhoPlays final : public LevelPlayer {
    public:
        explicit WhoPlays(Parts& parts) : parts_(parts) {}
        int level() const override;
        int entrance() const override;
        void stand_at(Point entrance) override;
        Point place() const override;
        void show_status() override;

    private:
        Parts& parts_;
    };
    struct LevelAndThings {
        LevelAndThings(Parts& parts, ThingMaker& maker);
        Level level;
        PlacedThings things;
    };

    LevelStepEnd::Parts parts_of_run();
    void note_place();  // in the story: here the player can go on another time

    Parts& parts_;
    Maker maker_{parts_};
    WhoPlays player_{parts_};
    std::optional<LevelAndThings> one_;
};

}  // namespace game
