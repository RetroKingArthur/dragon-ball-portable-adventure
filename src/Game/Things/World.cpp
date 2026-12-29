#include "Game/Things/World.hpp"

#include "Game/Enemies/Demons/DevilRays.hpp"
#include "Game/Enemies/Enemy.hpp"
#include "Game/Levels/Shocks.hpp"
#include "Game/Parts.hpp"
#include "Game/Things/PlacedThing.hpp"

namespace game {

// Whoever shakes the level asks for it only as long as it runs
class World::RunningShake final : public LevelShake {
public:
    explicit RunningShake(World& world) : LevelShake(world), world_(world) {}
    ~RunningShake() override { world_.shake_ = nullptr; }

private:
    World& world_;
};

World::World(Parts& parts) : parts_(parts), data_(parts.assets), pictures_(parts.graphics.animator(), parts.graphics.palettes(), parts.graphics.tiles()) {}

void World::begin_shakes() {
    auto shake = std::make_unique<RunningShake>(*this);
    shake_ = shake.get();
    parts_.screens.start(std::move(shake));
}

// --- The level

Level& World::level_now() const { return parts_.level.level(); }
LevelState& World::level() { return parts_.level_state(); }
const ScreenTools& World::tools() const { return parts_.tools; }
Save& World::save() { return parts_.save(); }
RockCrushing* World::rock_crushing() { return parts_.small_games.rock_crushing(); }
Level& World::whole_level() { return level_now(); }
PlacedThings& World::placed_things() { return parts_.level.things(); }

void World::change_level(const std::function<void(Level&)>& what) { what(level_now()); }

std::uint16_t& World::level_speed() { return parts_.played.speed; }

void World::look_at(Body::Pair place) {
    if (level_now().loading()) return;
    level_now().follow({place.x >> 8, place.y >> 8});
    placed_things().follow_camera();
}

void World::wear_off_camera_shift() {
    level_now().camera().wear_off_shift();
}

Point& World::camera_shift() { return level_now().camera().shift(); }
Body::Pair World::camera() const { return {level_now().camera().x(), level_now().camera().y()}; }

Area World::window() const {
    const PlacedThings& things = parts_.level.things();
    const Point corner = things.corner();
    return {corner.x, corner.y, corner.x + things.window().width, corner.y + things.window().height};
}

int World::width() const { return level_now().width(); }
int World::height() const { return level_now().height(); }

// --- What comes and goes

void World::add(std::unique_ptr<Screen> thing) { parts_.screens.start(std::move(thing)); }

ThingState* World::make(std::unique_ptr<Thing> thing) { return find(parts_.things.start(std::move(thing))); }

PlacedState* World::place(const ThingPlace& what) {
    const ThingName thing = parts_.things.make(what);
    return thing == ThingName::nobody ? nullptr : &parts_.things.placed(thing);
}

void World::forget(const ThingPlace& place) {
    placed_things().forget(place.list, place.id);
}

void World::was_found(const ThingPlace& place) {
    if (place.find) save().find(static_cast<std::uint8_t>(*place.find));
}

void World::has_gone(const PlacedState& thing) { parts_.things.give_place_back(thing.entry); }
std::array<std::uint16_t, 3> World::beaten() const { return parts_.played.beaten; }

void World::count_beaten(int group, int more) {
    std::uint16_t& count = parts_.played.beaten.at(static_cast<std::size_t>(group));
    count = static_cast<std::uint16_t>(count + more);
}

void World::forget_beaten(int group) { parts_.played.beaten.at(static_cast<std::size_t>(group)) = 0; }
void World::show_boss(PlacedState& boss) { parts_.status.show_boss(boss); }

ThingState* World::find(ThingName name) { return name == ThingName::nobody ? nullptr : &parts_.things.at(name); }
ThingName World::name_of(const ThingState& thing) { return parts_.things.name_of(thing); }

// --- The player and others

PlayerState& World::player() { return parts_.player_state(); }
std::uint16_t World::buttons() const { return parts_.now.held & Actions::of_the_original; }
void World::press(std::uint16_t held) { parts_.now.held = Actions::with_those_of_menus(held); }
void World::press_shortly(std::uint16_t pressed) { parts_.now.pressed = Actions::with_those_of_menus(pressed); }

bool World::pose_player(int pose, int entrance) {
    constexpr int at_once = 0xff;
    return parts_.player.leave(entrance, pose == at_once);
}

void World::cheer_if_done() { parts_.player.cheer_if_done(); }

void World::call_cloud() {
    parts_.player.call_cloud();
}

void World::leave_cloud() {
    parts_.player.leave_cloud();
}

bool World::hold_player(ThingState& grip, const std::vector<int>& times) {
    return parts_.player.hold(grip, times);
}

void World::hold_enemy(ThingState& enemy, ThingState& grip, const std::vector<int>& times) {
    if (auto* const own = dynamic_cast<Enemy*>(parts_.things.running(name_of(enemy))); own != nullptr) own->hold(grip, times);
}

bool World::is_player_dizzy() { return parts_.player.is_dizzy(); }
bool World::is_player_on_foot() { return parts_.player.is_on_foot(); }

void World::ray_has_hit(ThingState& ray, ThingState& who) {
    if (auto* const own = dynamic_cast<DevilsRay*>(parts_.things.running(name_of(ray))); own != nullptr) own->has_hit(who);
}

bool World::is_flung(const ThingState& enemy) {
    const auto* const own = dynamic_cast<const Enemy*>(parts_.things.running(name_of(enemy)));
    return own != nullptr && own->reaction() == Enemy::Reaction::flung;
}

ThingName World::nearest_enemy() { return parts_.contacts.nearest_enemy(); }
bool World::is_usual_enemy(const PlacedState& thing) { return parts_.things.place(thing.entry).kind < static_cast<int>(PlacedKind::first_boss); }

// --- Floors, walls and hits

void World::touch(Body& body, std::uint32_t maker) {
    Ground& ground = parts_.contacts.around(body, ThingName{maker});
    body.limits = level_now().space_for(Level::Freedom::usual);
    ground.stop(body);
}

void World::touch(ThingState& thing) {
    Body body = thing.body();
    if (body.goes_through && body.is_still) return;
    Ground& ground = parts_.contacts.around(thing);
    body.limits = space_for(thing);
    ground.stop(body);
    thing.take(body);
}

Area World::space_for(const ThingState& thing) {
    using enum Level::Freedom;
    const auto freedom = [&] {
        if (thing.kind == ThingState::Kind::placed) {
            const int kind = parts_.things.place(static_cast<const PlacedState&>(thing).entry).kind;
            return kind >= static_cast<int>(PlacedKind::first_boss) && kind <= static_cast<int>(PlacedKind::last_boss) ? boss : enemy;
        }
        return thing.kind == ThingState::Kind::helper && !thing.flags.is_still ? beyond : usual;
    };
    return level_now().space_for(freedom());
}

Ground& World::ground_around(const ThingState& thing) { return parts_.contacts.around(thing); }
void World::add_solid(const ThingState& thing) { parts_.contacts.add_solid(thing); }
void World::add_to_hits(const ThingState& thing) { parts_.contacts.add_to_hits(thing); }

// --- What is seen

void World::show(ThingSprite& sprite, bool piece_by_piece) {
    engine::SpriteList& sprites = parts_.graphics.sprites();
    const int before = sprites.count();
    const auto pieces = sprites.show(sprite.read(), piece_by_piece);
    if (!pieces) return;
    sprite.pieces = static_cast<std::uint8_t>(*pieces);
    if (sprites.count() != before) sprite.first_piece = static_cast<std::uint8_t>(before);
}

void World::show_hit(const ThingState& thing, Body::Pair from, int health, bool short_time) { parts_.status.show_hit(thing, from, health, short_time); }
void World::show_won(const ThingState& thing, Body::Pair from, int points, bool in_front) { parts_.status.show_won(thing, from, points, in_front); }
void World::show_sign(StatusSign sign) { parts_.status.show_sign(sign); }
bool World::shows_hits() { return parts_.status.shows_hits(); }
void World::count_hits(const PlacedState& enemy) { parts_.status.count_hits(enemy); }
void World::shine_energy() { parts_.status.shine_energy(); }
void World::draw_status_again() { parts_.status.draw_later(); }
void World::remove_status() { parts_.status.remove(); }
void World::show_new_face() { parts_.status.show_new_face(); }

// --- What happens to everybody

void World::make_player_stronger(PlacedKind by) {
    parts_.tasks.end(parts_.tasks.current());  // the window that asks for it goes first
    parts_.player.make_stronger(by);
}

bool World::is_shown() { return parts_.fades.screen_is_still(); }

void World::fade_to_black() {
    constexpr std::int16_t slow = 128;
    parts_.fades.start(engine::ScreenFade::Way::to_black).speed = slow;
}

void World::leave_level() {
    parts_.level.close();
    parts_.screens.end_all();
}

void World::show_game_over() {
    leave_level();
    parts_.level.forget_things();
    parts_.ways.show_game_over();
}

void World::open_menu() { parts_.menus.open_collection(); }
void World::begin_scene(int number, int then) { parts_.scenes.start(number, static_cast<SceneThen>(then)); }

void World::shake(int strength) {
    if (shake_ == nullptr) return;
    shake_->start(strength);
}

void World::flash(const char* name) { add(std::make_unique<ScreenFlash>(*this, data_.flash(name))); }
void World::stop(int steps) { add(std::make_unique<StageStop>(*this, StageStop::How::stop, steps)); }
void World::slow(int steps) { add(std::make_unique<StageStop>(*this, StageStop::How::slow, steps)); }

void World::stop_then_slow() {
    constexpr int steps = 180;
    add(std::make_unique<StageStop>(*this, StageStop::How::stop_then_slow, steps));
}

bool World::is_paused() const { return parts_.now.paused; }

}  // namespace game
