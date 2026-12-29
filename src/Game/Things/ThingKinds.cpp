#include "Game/Things/ThingKinds.hpp"

#include "Game/Enemies/Machines/AirCar.hpp"
#include "Game/Enemies/Wilds/Bandit.hpp"
#include "Game/Enemies/Wilds/Bat.hpp"
#include "Game/Enemies/Wilds/BearThief.hpp"
#include "Game/Enemies/Demons/BigDemon.hpp"
#include "Game/Enemies/RedRibbon/Blue.hpp"
#include "Game/Enemies/Demons/Demon.hpp"
#include "Game/Enemies/Machines/Drone.hpp"
#include "Game/Enemies/Fighters/Giran.hpp"
#include "Game/Enemies/Fighters/Goku.hpp"
#include "Game/Enemies/RedRibbon/IceBlock.hpp"
#include "Game/Enemies/RedRibbon/Buyon.hpp"
#include "Game/Enemies/Demons/Devil.hpp"
#include "Game/Enemies/RedRibbon/GiantMissile.hpp"
#include "Game/Enemies/PilafsMachines/GreatRobot.hpp"
#include "Game/Enemies/PilafsMachines/BattleJacket.hpp"
#include "Game/Enemies/Demons/Imp.hpp"
#include "Game/Enemies/Machines/IronBall.hpp"
#include "Game/Enemies/Fighters/Krillin.hpp"
#include "Game/Enemies/RedRibbon/MetalBoss.hpp"
#include "Game/Enemies/RedRibbon/MetalMan.hpp"
#include "Game/Enemies/RedRibbon/Ninja.hpp"
#include "Game/Enemies/Wilds/Pterosaur.hpp"
#include "Game/Enemies/Machines/PirateRobot.hpp"
#include "Game/Enemies/Fighters/Puar.hpp"
#include "Game/Enemies/Machines/Robot.hpp"
#include "Game/Enemies/PilafsMachines/RoundRobot.hpp"
#include "Game/Enemies/RedRibbon/Soldier.hpp"
#include "Game/Enemies/Machines/SpyCamera.hpp"
#include "Game/Enemies/PilafsMachines/WalkerRobot.hpp"
#include "Game/Enemies/Demons/WingedDemon.hpp"
#include "Game/Enemies/Wilds/Wolf.hpp"
#include "Game/Enemies/Fighters/Yamcha.hpp"
#include "Game/Things/PlayerState.hpp"
#include "Game/Things/Props/BreakableBlock.hpp"
#include "Game/Things/Props/Bystander.hpp"
#include "Game/Things/Props/ClosedFight.hpp"
#include "Game/Things/Props/EnemyMaker.hpp"
#include "Game/Things/Props/FoundThing.hpp"
#include "Game/Things/Props/Gates.hpp"
#include "Game/Things/Props/Korin.hpp"
#include "Game/Things/Props/LevelFronts.hpp"
#include "Game/Things/Props/MovingLevel.hpp"
#include "Game/Things/Props/PoleHint.hpp"
#include "Game/Things/Props/Rocks.hpp"
#include "Game/Things/Props/Spikes.hpp"
#include "Game/Things/Props/Unseen.hpp"
#include "Game/Things/Props/Visitor.hpp"

namespace game {

namespace {

std::unique_ptr<Thing> make_enemy(Surroundings& around, const ThingPlace& place) {
    switch (static_cast<PlacedKind>(place.kind)) {
        case PlacedKind::bandit:
        case PlacedKind::bandit_2: return std::make_unique<Bandit>(around, place);
        case PlacedKind::bat: return std::make_unique<Bat>(around, place);
        case PlacedKind::pterosaur: return std::make_unique<Pterosaur>(around, place);
        case PlacedKind::soldier:
        case PlacedKind::soldier_2: return std::make_unique<Soldier>(around, place);
        case PlacedKind::wolf: return std::make_unique<Wolf>(around, place);
        case PlacedKind::air_car: return std::make_unique<AirCar>(around, place);
        case PlacedKind::demon: return std::make_unique<Demon>(around, place);
        case PlacedKind::drone: return std::make_unique<Drone>(around, place);
        case PlacedKind::bear_thief: return std::make_unique<BearThief>(around, place);
        case PlacedKind::big_demon: return std::make_unique<BigDemon>(around, place);
        case PlacedKind::blue: return std::make_unique<Blue>(around, place);
        case PlacedKind::winged_demon: return std::make_unique<WingedDemon>(around, place);
        case PlacedKind::metal_boss: return std::make_unique<MetalBoss>(around, place);
        case PlacedKind::pirate_robot: return std::make_unique<PirateRobot>(around, place);
        case PlacedKind::round_robot: return std::make_unique<RoundRobot>(around, place);
        case PlacedKind::walker_robot: return std::make_unique<WalkerRobot>(around, place);
        case PlacedKind::great_robot: return std::make_unique<GreatRobot>(around, place);
        case PlacedKind::battle_jacket: return std::make_unique<BattleJacket>(around, place);
        case PlacedKind::giant_missile: return std::make_unique<GiantMissile>(around, place);
        case PlacedKind::buyon: return std::make_unique<Buyon>(around, place);
        case PlacedKind::devil: return std::make_unique<Devil>(around, place);
        case PlacedKind::ninja: {
            constexpr int group = 6;
            if (place.variant == group) return std::make_unique<NinjaGroup>(around, place);
            return std::make_unique<Ninja>(around, place);
        }
        case PlacedKind::goku: return std::make_unique<Goku>(around, place);
        case PlacedKind::krillin:
        case PlacedKind::krillin_again: {
            // Nobody fights against himself
            const bool is_player = around.player().character == 1 && !around.level().mode.chosen_level;
            if (is_player && place.colour == 0 && place.variant == 0) return std::make_unique<Goku>(around, place);
            return std::make_unique<Krillin>(around, place);
        }
        case PlacedKind::puar: return std::make_unique<Puar>(around, place);
        case PlacedKind::yamcha:
        case PlacedKind::yamcha_again: return std::make_unique<Yamcha>(around, place);
        case PlacedKind::giran: return std::make_unique<Giran>(around, place);
        case PlacedKind::imp: return std::make_unique<Imp>(around, place);
        case PlacedKind::metal_man: return std::make_unique<MetalMan>(around, place);
        case PlacedKind::robot: return std::make_unique<Robot>(around, place);
        default: return nullptr;
    }
}

// What there is to find, who stands about, and what a level is made of
std::unique_ptr<Thing> make_other(Surroundings& around, const ThingPlace& place) {
    switch (static_cast<PlacedKind>(place.kind)) {
        case PlacedKind::energy_1:
        case PlacedKind::energy_2:
        case PlacedKind::energy_3:
        case PlacedKind::energy_4:
        case PlacedKind::invincible:
        case PlacedKind::charge:
        case PlacedKind::life:
        case PlacedKind::time:
        case PlacedKind::points: return std::make_unique<Item>(around, place);
        case PlacedKind::more_health:
        case PlacedKind::more_strength:
        case PlacedKind::more_energy:
        case PlacedKind::new_thing: return std::make_unique<NewThing>(around, place);
        case PlacedKind::collected: return std::make_unique<CharacterFigure>(around, place);
        case PlacedKind::ribbon_stone:
        case PlacedKind::roshi:
        case PlacedKind::bulma:
        case PlacedKind::oolong: return std::make_unique<Bystander>(around, place);
        case PlacedKind::turtle:
        case PlacedKind::tien:
        case PlacedKind::piccolo: return std::make_unique<Walker>(around, place);
        case PlacedKind::pilaf:
        case PlacedKind::shu:
        case PlacedKind::mai: return std::make_unique<PilafCrew>(around, place);
        case PlacedKind::old_man: return std::make_unique<OldMan>(around, place);
        case PlacedKind::platform: return std::make_unique<Platform>(around, place);
        case PlacedKind::cloud_rider: return std::make_unique<CloudRider>(around, place);
        case PlacedKind::pole_hint: return std::make_unique<PoleHint>(around, place);
        case PlacedKind::spikes: return std::make_unique<Spikes>(around, place);
        case PlacedKind::boulder: return std::make_unique<Boulder>(around, place);
        case PlacedKind::stone: return std::make_unique<Stone>(around, place);
        case PlacedKind::exit: return std::make_unique<Exit>(around, place);
        case PlacedKind::enemy_maker: return std::make_unique<EnemyMaker>(around, place);
        case PlacedKind::arena: return std::make_unique<ClosedFight>(around, place);
        case PlacedKind::entrance: return std::make_unique<Entrance>(around, place);
        case PlacedKind::korin: return std::make_unique<Korin>(around, place);
        case PlacedKind::breakable_tile: return std::make_unique<BreakableBlock>(around, place);
        case PlacedKind::front_layer: return std::make_unique<CloudyFront>(around, place);
        case PlacedKind::hit_area: return std::make_unique<HurtingPlace>(around, place);
        case PlacedKind::moving_limits: return std::make_unique<MovingLimits>(around, place);
        case PlacedKind::endless_level: return std::make_unique<EndlessLevel>(around, place);
        case PlacedKind::wavy_layer: return std::make_unique<WavyFront>(around, place);
        case PlacedKind::wave_maker: return std::make_unique<WaveMaker>(around, place);
        case PlacedKind::go_sign: return std::make_unique<WaySign>(around, place);
        case PlacedKind::iron_ball: return std::make_unique<IronBall>(around, place);
        case PlacedKind::spy_camera: return std::make_unique<SpyCamera>(around, place);
        case PlacedKind::ice_block: return std::make_unique<IceBlock>(around, place);
        default: return nullptr;
    }
}

}  // namespace

std::unique_ptr<Thing> make_placed_thing(Surroundings& around, const ThingPlace& place) {
    if (auto enemy = make_enemy(around, place); enemy != nullptr) return enemy;
    return make_other(around, place);
}

}  // namespace game
