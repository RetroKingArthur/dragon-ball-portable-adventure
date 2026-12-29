#pragma once
// All parts of the running game. Each of them knows the others through this.
#include "Engine/Assets/Assets.hpp"
#include "Engine/Audio/SoundMachine.hpp"
#include "Engine/Core/Maths/Random.hpp"
#include "Engine/Core/Timing/TaskList.hpp"
#include "Engine/Renderer/Fades/FadeRunner.hpp"
#include "Engine/Renderer/Graphics.hpp"
#include "Game/Fight/FightRun.hpp"
#include "Game/Levels/MotionTasks.hpp"
#include "Game/Levels/PlayedLevel.hpp"
#include "Game/Levels/RunningLevel.hpp"
#include "Game/Menus/InLevel/OpenMenus.hpp"
#include "Game/Menus/MovingBackground.hpp"
#include "Game/Menus/PageLetters.hpp"
#include "Game/Network/SharedSteps.hpp"
#include "Game/StepState.hpp"
#include "Game/Player/PlayerControl.hpp"
#include "Game/Saving/SaveSpace.hpp"
#include "Game/Scenes/ScenePlayer.hpp"
#include "Game/Screens/RunningScreens.hpp"
#include "Game/Screens/Ways.hpp"
#include "Game/SmallGames/Arenas.hpp"
#include "Game/Status/StatusParts.hpp"
#include "Game/Texts/Dialog.hpp"
#include "Game/Texts/OwnWords.hpp"
#include "Game/Things/Contacts.hpp"
#include "Game/Things/ThingStore.hpp"
#include "Game/Things/World.hpp"

namespace game {

struct Parts {
    // The converted data have to stay as long as this
    explicit Parts(const engine::Assets& converted);
    ~Parts();
    Parts(const Parts&) = delete;
    Parts& operator=(const Parts&) = delete;

    const engine::Assets& assets;

    StepState now;
    PlayedLevel played;
    LevelState& level_state() { return played.state; }
    PlayerState& player_state() { return played.player; }
    Save& save() { return saves.known().now; }
    Input input() const;

    engine::TaskList tasks;
    engine::Graphics graphics{assets};
    engine::FadeRunner fades{tasks, graphics};
    engine::sound::SoundLibrary sounds = assets.sounds();
    engine::sound::SoundMachine sound;
    engine::Json music = assets.table("music/" + assets.music().front());  // which songs play where
    engine::Random random{now.random};
    Texts texts{assets, sound, graphics.animator(), graphics.sprites()};
    OwnWords words;
    const PageLetters letters{texts.books(), graphics.sprite_data()};
    bool saved_changed = false;
    SaveSpace saves{sound, [this](bool changed) {
                        saved_changed |= changed;
                        graphics.prepared().lines.used = false;
                    },
                    [this] { saved_changed = true; }};
    const MenuLevels menu_levels{assets};
    PlayerChoices* choices = nullptr;
    NetworkPlay nobody;  // until the program offers a way to somebody
    NetworkPlay* network = &nobody;
    SharedSteps shared{network, random};

    RunningScreens screens{*this};
    ScenePlayer scenes{*this};
    Ways ways{*this};
    const ScreenTools tools{assets, graphics.display(), graphics.palettes(), sound, music, graphics.animator(), graphics.sprites(), graphics.tiles(), fades, random, texts, saves.games(), ways, choices, network, shared, words, letters};

    ThingStore things{*this};
    MotionTasks motions{*this};
    RunningLevel level{*this};
    Contacts contacts{*this};
    World world{*this};
    PlayerControl player{*this};
    StatusParts status{*this};
    Arenas small_games{*this};
    OpenMenus menus{*this};
    FightRun fight{*this};
};

}  // namespace game
