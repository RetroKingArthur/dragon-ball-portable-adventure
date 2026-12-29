#pragma once
// The tables of the fights of two, read once.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Renderer/Sprites/SpriteData.hpp"
#include "Game/Fight/Display/BeamKinds.hpp"
#include "Game/Fight/Pilots/ComputerKnowledge.hpp"
#include "Game/Fight/Fighters/FighterSheet.hpp"

#include <array>
#include <vector>

namespace game {

struct FighterKind {
    FighterShape shape;
    FighterShape shape_in_air;
    std::vector<engine::Colour> flash_colours;
    int hurt_voice = 0;  // 0: none
    int beaten_voice = 0;
};

// How far a picture jumps after a hit; counted from the end
class Shakes {
public:
    struct Jump {
        int x = 0;
        int y = 0;
    };
    explicit Shakes(const engine::Json& list);
    int steps(int kind) const { return static_cast<int>(shakes_.at(static_cast<std::size_t>(kind)).size()); }
    Jump jump(int kind, int left) const;

private:
    std::vector<std::vector<Jump>> shakes_;
};

struct FightData {
    explicit FightData(const engine::Assets& assets);
    void load_words(const engine::Assets& assets);  // what differs from language to language
    void load_songs(const engine::Json& music);            // the table of the music that is chosen

    struct Effect {
        engine::AnimationName animation;
        int room = 0;            // for tiles, in bytes; 0: they are always there
        bool on_screen = false;  // its place is one of the screen, not of the stage
        bool fast = false;
    };
    struct Piece {
        engine::AnimationName animation;
        int x = 0;
        int y = 0;
        int room = 0;  // where its tiles begin, in bytes
    };
    struct StoryFight {
        struct Contestant {
            int character = 0;
            int look = 0;
            int health = 0;
            int energy_cells = 0;
        };
        std::array<Contestant, 2> contestants;
        int style = 0;
        int stage = 0;
        int seconds = 0;
    };
    std::vector<FighterKind> fighters;
    Shakes shakes;
    BeamKinds beams;
    ComputerKnowledge computer;
    FighterSheets sheets;
    std::vector<Effect> effects;
    std::vector<engine::Colour> health_colours;  // of the bars that lie one over the other
    std::vector<int> name_widths;
    std::vector<Piece> pause_menu;
    std::vector<Piece> pause_question;
    std::vector<StoryFight> story_fights;  // of the easy, the normal and the hard game
    std::vector<int> story_songs;          // of each of them
    std::vector<int> versus_songs;         // of each stage
    std::vector<std::vector<int>> versus_styles;  // of the computer, by difficulty and character

    const FighterKind& fighter(int character) const { return fighters.at(static_cast<std::size_t>(character)); }
    const Effect& effect(int kind) const { return effects.at(static_cast<std::size_t>(kind)); }
};

}  // namespace game
