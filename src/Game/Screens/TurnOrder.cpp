#include "Game/Screens/TurnOrder.hpp"

#include "Game/Ending/Ending.hpp"
#include "Game/Ending/EndingNames.hpp"
#include "Game/Ending/EndingPictures.hpp"
#include "Game/Ending/Flyers.hpp"
#include "Game/Enemies/Demons/BigDemon.hpp"
#include "Game/Enemies/Demons/MouthRay.hpp"
#include "Game/Scenes/LastBlowFigures.hpp"
#include "Game/Enemies/Enemy.hpp"
#include "Game/Enemies/Fighters/Giran.hpp"
#include "Game/Enemies/Fighters/Goku.hpp"
#include "Game/Enemies/Fighters/Krillin.hpp"
#include "Game/Enemies/Fighters/Yamcha.hpp"
#include "Game/Enemies/Grip.hpp"
#include "Game/Enemies/Machines/IronBall.hpp"
#include "Game/Enemies/Machines/PirateRobot.hpp"
#include "Game/Enemies/Machines/SpyCamera.hpp"
#include "Game/Enemies/PilafsMachines/BattleJacket.hpp"
#include "Game/Enemies/PilafsMachines/RoundRobot.hpp"
#include "Game/Enemies/PilafsMachines/WalkerRobot.hpp"
#include "Game/Enemies/RedRibbon/Blue.hpp"
#include "Game/Enemies/RedRibbon/Buyon.hpp"
#include "Game/Enemies/RedRibbon/IceBlock.hpp"
#include "Game/Enemies/RedRibbon/MetalBoss.hpp"
#include "Game/Enemies/RedRibbon/MetalShell.hpp"
#include "Game/Enemies/RedRibbon/Ninja.hpp"
#include "Game/Enemies/Wilds/BearThief.hpp"
#include "Game/Fight/Display/FightBars.hpp"
#include "Game/Fight/Display/FightBeams.hpp"
#include "Game/Fight/Display/FightCamera.hpp"
#include "Game/Fight/Display/FightEffects.hpp"
#include "Game/Fight/Fighters/FighterTurn.hpp"
#include "Game/Fight/GreatAttacks/GreatAttacks.hpp"
#include "Game/Fight/Pilots/ComputerPilot.hpp"
#include "Game/Fight/Pilots/PlayerPilot.hpp"
#include "Game/Fight/Rules/FightBoxes.hpp"
#include "Game/Fight/StoryGoals.hpp"
#include "Game/Levels/LevelOpening.hpp"
#include "Game/Levels/LevelStepEnd.hpp"
#include "Game/Levels/Motions.hpp"
#include "Game/Levels/Shocks.hpp"
#include "Game/Menus/Boxes.hpp"
#include "Game/Menus/Collection/Collection.hpp"
#include "Game/Menus/Collection/CollectionVisit.hpp"
#include "Game/Menus/InLevel/LevelPauseMenu.hpp"
#include "Game/Menus/Main/MainMenu.hpp"
#include "Game/Menus/Main/SaveSlots.hpp"
#include "Game/Menus/Main/SettingsMenu.hpp"
#include "Game/Menus/Main/Title.hpp"
#include "Game/Menus/MovingBackground.hpp"
#include "Game/Network/LostConnection.hpp"
#include "Game/Network/NetworkScreen.hpp"
#include "Game/Opening/Logos.hpp"
#include "Game/Opening/OpeningFigures.hpp"
#include "Game/Outcome/GameOver.hpp"
#include "Game/Outcome/PointsPanel.hpp"
#include "Game/Outcome/ResultScreen.hpp"
#include "Game/Player/Helpers/Helpers.hpp"
#include "Game/Saving/PlayClock.hpp"
#include "Game/Scenes/Announcement.hpp"
#include "Game/Scenes/Kamehameha.hpp"
#include "Game/Scenes/SceneFigures.hpp"
#include "Game/Scenes/SceneRun.hpp"
#include "Game/Scenes/StoryScene.hpp"
#include "Game/Screens/NoteScreen.hpp"
#include "Game/Screens/TimedFade.hpp"
#include "Game/SmallGames/CatchKorin.hpp"
#include "Game/SmallGames/NumberDisplay.hpp"
#include "Game/SmallGames/RockCrushing.hpp"
#include "Game/Status/BossBar.hpp"
#include "Game/Status/RisingPoints.hpp"
#include "Game/Status/StatusDisplay.hpp"
#include "Game/Talks/Talk.hpp"
#include "Game/Talks/TalkSkip.hpp"
#include "Game/Things/Pictures/ColourFlicker.hpp"
#include "Game/Things/Pictures/Puff.hpp"
#include "Game/Things/Props/BreakableBlock.hpp"
#include "Game/Things/Props/ClosedFight.hpp"
#include "Game/Things/Props/EnemyMaker.hpp"
#include "Game/Things/Props/FoundWindow.hpp"
#include "Game/Things/Props/Gates.hpp"
#include "Game/Things/Props/Korin.hpp"
#include "Game/Things/Props/LevelFronts.hpp"
#include "Game/Things/Props/MovingLevel.hpp"
#include "Game/Things/Props/Unseen.hpp"
#include "Game/Things/Shots.hpp"
#include "Game/Versus/FighterCard.hpp"
#include "Game/Versus/FighterChoice.hpp"
#include "Game/Versus/FighterPicture.hpp"
#include "Game/Versus/HealthPanel.hpp"
#include "Game/Versus/FightersOfTwo.hpp"
#include "Game/Versus/VersusName.hpp"
#include "Game/Versus/VersusScreen.hpp"
#include "Game/WorldMap/WorldMap.hpp"

#include <map>
#include <stdexcept>
#include <string>
#include <typeindex>

namespace game {
namespace {

constexpr auto runs = engine::TaskList::Pause::runs;
constexpr int usual_thing = 0x3500;

int number_of_helper(const PlayerHelper& helper) {
    switch (helper.turn()) {
    case PlayerHelper::Turn::next: return 0x1001;
    case PlayerHelper::Turn::then: return 0x1002;
    case PlayerHelper::Turn::among_others: return usual_thing;
    case PlayerHelper::Turn::after_others: return usual_thing + 1;
    case PlayerHelper::Turn::after_these: return usual_thing + 2;
    default: return 0x5000;
    }
}

const std::map<std::type_index, int>& numbers_of_things() {
    static const std::map<std::type_index, int> numbers{
        {typeid(EndlessLevel), 0x5064},
        {typeid(MovingLimits), 0x5065},
        {typeid(CloudyFront), 0x5066},
        {typeid(WaySign), 0x5000},
        {typeid(KorinShadow), 0x5000},
        {typeid(SpyLight), 0x3501},
        {typeid(IronBallWall), 0x3502},
        {typeid(FlungBody), 0x3502},
        {typeid(MetalShell), 0x3502},
        {typeid(GokusPole), 0x3501},
        {typeid(TurtleWaveLight), 0x5000},
        {typeid(StrangeLight), 0x3501},
        {typeid(MouthRay), 0x5000},
        {typeid(NinjaGroup), 0x34f6},
        {typeid(Grip), 0x3502},
        {typeid(RoundRobotArms), 0x3501},
        {typeid(RoundRobotFlames), 0x3501},
        {typeid(BombInHand), 0x3501},
        {typeid(BuyonsArm), 0x3501},
        {typeid(MetalHead), 0x3502},
        {typeid(Flash), 0x5000},
    };
    return numbers;
}

using Turns = std::map<std::type_index, Turn>;

// Menus, choices and results
Turns turns_of_screens() {
    return {
        {typeid(Logos), {.number = 0x200}},
        {typeid(Title), {.number = 0x200}},
        {typeid(SaveSlots), {.number = 0x100}},
        {typeid(MainMenu), {.number = 0x200}},
        {typeid(SettingsMenu), {.number = 0x100}},
        {typeid(Collection), {.number = 0x200, .in_pause = runs, .maps_wait = true}},
        {typeid(CollectionVisit), {.number = 0x10, .in_pause = runs}},
        {typeid(ChoiceBox), {.number = 0x300, .in_pause = runs}},
        {typeid(SoundTest), {.number = 0x300, .in_pause = runs}},
        {typeid(EraseBox), {.number = 0x300, .in_pause = runs}},
        {typeid(CharacterBox), {.number = 0x300, .in_pause = runs}},
        {typeid(FrameBox), {.number = 0x200}},
        {typeid(MovingBackground), {.number = 0x200, .maps_wait = true}},
        {typeid(NoteScreen), {.number = 0x200}},
        {typeid(TimedFade), {.number = 0x800}},
        {typeid(WorldMap), {.number = 0x1000}},
        {typeid(FighterChoice), {.number = 0x200, .maps_wait = true}},
        {typeid(FighterCard), {.number = 0x300}},
        {typeid(FighterPicture), {.number = 0x200}},
        {typeid(HealthPanel), {.number = 0x210}},
        {typeid(FightersOfTwo), {.number = 0x200, .maps_wait = true}},
        {typeid(FightOptions), {.number = 0x210}},
        {typeid(VersusScreen), {.number = 0x200, .maps_wait = true}},
        {typeid(VersusName), {.number = 0x300}},
        {typeid(NetworkScreen), {.number = 0x100}},
        {typeid(LostConnection), {.number = 0x200}},
        {typeid(GameOver), {.number = 0x2000}},
        {typeid(FallingText), {.number = 0x1fff}},
        {typeid(GoOnFade), {.number = 0x1fff}},
        {typeid(ResultScreen), {.number = 0x1000}},
        {typeid(PointsPanel), {.number = 0xfffe}},
    };
}

// Opening, scenes, talks and ending
Turns turns_of_stories() {
    return {
        {typeid(AnnouncementScene), {.number = 0x200}},
        {typeid(KamehamehaScene), {.number = 0x200}},
        {typeid(SceneRun), {.number = 0x200}},
        {typeid(StoryScene), {.number = 0x200}},
        {typeid(ScenePicture), {.number = 0x200, .maps_wait = true}},
        {typeid(Talk), {.number = 0x100}},
        {typeid(TalkSkip), {.number = 0xff}},
        {typeid(FlyingNimbus), {.number = 0x201}},
        {typeid(FallingWish), {.number = 0x201}},
        {typeid(FallingStones), {.number = 0x201}},
        {typeid(Halo), {.number = 0x201}},
        {typeid(RisingGoku), {.number = 0x200, .maps_wait = true}},
        {typeid(BlowFigure), {.number = 0x201}},
        {typeid(Clouds), {.number = 0x201}},
        {typeid(Opening), {.number = 0x200}},
        {typeid(PassingNimbus), {.number = 0x300}},
        {typeid(SlidingPicture), {.number = 0x400}},
        {typeid(BallCircle), {.number = 0x400}},
        {typeid(GoWhite), {.number = 0x1000}},
        {typeid(Ending), {.number = 0x1000}},
        {typeid(EndingPictures), {.number = 0x2000}},
        {typeid(EndingNames), {.number = 0x2000}},
        {typeid(NimbusRider), {.number = 0x2000}},
        {typeid(FarFlyer), {.number = 0x2000}},
    };
}

// What goes on in a level, and the small games
Turns turns_of_levels() {
    return {
        {typeid(PlayClock), {.number = 0x100}},
        {typeid(LevelOpening), {.number = 0x7fff}},
        {typeid(LevelStepEnd), {.number = 0xfffc}},
        {typeid(LevelPauseMenu), {.number = 0x10, .in_pause = runs}},
        {typeid(StatusDisplay), {.number = 0xfffd}},
        {typeid(BossBar), {.number = 0xfffe}},
        {typeid(NumberDisplay), {.number = 0xfffd}},
        {typeid(RisingPoints), {.number = 0x3500}},
        {typeid(FoundWindow), {.number = 0xff00, .in_pause = runs}},
        {typeid(CatchKorin), {.number = 0x1000}},
        {typeid(RockCrushing), {.number = 0x6000}},
        {typeid(ColourFlicker), {.number = 0x5000}},
        {typeid(Puff), {.number = 0x5000}},
        {typeid(Spark), {.number = 0x5000}},
        {typeid(Debris), {.number = 0x3500}},
        {typeid(ScreenFlash), {.number = 0x5000}},
        {typeid(ColdWind), {.number = 0x350a}},
        {typeid(StageStop), {.number = 0xfffe}},
        {typeid(PaletteGlow), {.number = 0x2000}},
        {typeid(DarkerLevel), {.number = 0x2000}},
        {typeid(LimitsMotion), {.number = 0x7fff}},
        {typeid(TileMotion), {.number = 0x7fff}},
        {typeid(ColourMotion), {.number = 0x7fff}},
    };
}

// Fights of two
Turns turns_of_fights() {
    return {
        {typeid(FightCamera), {.number = 0x1700}},
        {typeid(FightEffects), {.number = 0x1780}},
        {typeid(FighterFlash), {.number = 0x1681}},
        {typeid(SignFlash), {.number = 0x1781}},
        {typeid(Fight), {.number = 0x1010, .in_pause = runs}},
        {typeid(FightStepEnd), {.number = 0x1800, .in_pause = runs}},
        {typeid(SlowEnd), {.number = 0x100e}},
        {typeid(GoalWatcher), {.number = 0x17ff}},
        {typeid(PlayerPilot), {.number = 0x1100}},
        {typeid(ComputerPilot), {.number = 0x1181}},
        {typeid(FighterTurn), {.number = 0x1300}},
        {typeid(FighterFigure), {.number = 0x1740}},
        {typeid(LoneBeam), {.number = 0x1302}},
        {typeid(FightBoxes), {.number = 0x1600}},
        {typeid(FightMovement), {.number = 0x1680}},
        {typeid(FightBars), {.number = 0x1710}},
        {typeid(BarSlide), {.number = 0x170f}},
        {typeid(StandingBars), {.number = 0x1080, .in_pause = runs}},
        {typeid(TimeOverSign), {.number = 0x1711}},
        {typeid(EnergyFlash), {.number = 0x1712}},
        {typeid(FightBeams), {.number = 0x1720, .maps_wait = true}},
    };
}

const Turns& turns_of_all() {
    static const Turns all = [] {
        Turns joined = turns_of_screens();
        for (Turns part : {turns_of_stories(), turns_of_levels(), turns_of_fights()}) joined.merge(part);
        return joined;
    }();
    return all;
}

// Some of a kind come before or after the others
int moved_by(const Screen& screen) {
    if (const auto* const slide = dynamic_cast<const BarSlide*>(&screen); slide != nullptr) return -slide->number();
    if (const auto* const turn = dynamic_cast<const FighterTurn*>(&screen); turn != nullptr) return turn->side();
    if (const auto* const figure = dynamic_cast<const FighterFigure*>(&screen); figure != nullptr) return figure->side();
    if (const auto* const flash = dynamic_cast<const EnergyFlash*>(&screen); flash != nullptr) return flash->side();
    if (const auto* const flicker = dynamic_cast<const ColourFlicker*>(&screen); flicker != nullptr && flicker->kind() == ColourFlicker::Kind::once) return 10;
    return 0;
}

}  // namespace

Turn turn_of(const Screen& screen) {
    if (const auto* const helper = dynamic_cast<const PlayerHelper*>(&screen); helper != nullptr) return {.number = number_of_helper(*helper)};
    if (dynamic_cast<const Thing*>(&screen) != nullptr) {
        const auto found = numbers_of_things().find(typeid(screen));
        return {.number = found != numbers_of_things().end() ? found->second : usual_thing};
    }
    if (dynamic_cast<const LevelShake*>(&screen) != nullptr) return {.number = 0xfffe};
    if (const auto* const puff = dynamic_cast<const Puff*>(&screen); puff != nullptr && puff->early()) return {.number = usual_thing};
    const auto found = turns_of_all().find(typeid(screen));
    if (found == turns_of_all().end()) throw std::logic_error(std::string("no turn is known for the screen ") + typeid(screen).name());
    Turn turn = found->second;
    turn.number += moved_by(screen);
    return turn;
}

}  // namespace game
