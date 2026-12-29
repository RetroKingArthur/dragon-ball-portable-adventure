#include "Game/WorldMap/WorldMap.hpp"

#include <algorithm>

namespace game {
namespace {

using Part = MapView::Part;
constexpr int song = 5;
constexpr int song_player = 0;
constexpr int steps_to_fade = 30;
constexpr int first_level_of_second_story = 18;
constexpr std::uint8_t no_new_level = 0xff;

enum Sound { move_cursor = 100, accept = 101, cancel = 102, step_away = 104, go = 105, no_way = 605 };

std::optional<Heading> heading_of(const Actions& held) {
    const bool up = held.has(Action::up);
    const bool down = held.has(Action::down);
    const bool left = held.has(Action::left);
    const bool right = held.has(Action::right);
    if ((up && down) || (left && right)) return std::nullopt;
    if (up) return left ? Heading::up_left : right ? Heading::up_right : Heading::up;
    if (down) return left ? Heading::down_left : right ? Heading::down_right : Heading::down;
    if (left) return Heading::left;
    if (right) return Heading::right;
    return std::nullopt;
}

}  // namespace

WorldMap::WorldMap(const ScreenTools& tools, Journey journey) : tools_(tools), data_(tools.assets.table("world-map"), journey) {}

WorldMap::~WorldMap() {
    if (view_ != nullptr) tools_.sound.stop_player(song_player);
}

void WorldMap::begin() {
    Save& save = tools_.saves.now();
    const auto reason = static_cast<Reason>(save.map_start);
    if (reason == Reason::from_menu) {
        save.unlocks.new_level = no_new_level;
        const int levels = save.progress.levels;
        const bool second_story = levels >= first_level_of_second_story;
        save.level = static_cast<std::uint8_t>(second_story ? first_level_of_second_story : levels);
        save.level2 = static_cast<std::uint8_t>(second_story ? levels - first_level_of_second_story : 0);
    }
    tools_.sound.stop_player(song_player);
    tools_.sound.start(song);
    view_ = std::make_unique<MapView>(tools_, data_, travel_);
    view_->set_up_screen();
    if (reason == Reason::nothing_done) save.forget_found();
    find_traveller(reason);
}

void WorldMap::find_traveller(Reason reason) {
    switch (data_.journey()) {
    case Journey::goku: find_goku(reason); break;
    case Journey::krillin: find_krillin(reason); break;
    case Journey::free:
        travel_.place = tools_.stage.map_place();
        if (reason == Reason::level_done) show_note(Note::saving);
        break;
    }
}

// The place that a level leads to; if the story ends there, the one where it takes place
int WorldMap::place_after(int row) const { return data_.progress(row).next.value_or(data_.progress(row).place); }

void WorldMap::go_on_from(int row, int to_row) {
    travel_.place = place_after(row);
    travel_.row = to_row;
    travel_.to_place = place_after(to_row);
}

void WorldMap::find_goku(Reason reason) {
    constexpr int last_row = 18;
    Save& save = tools_.saves.now();
    const int levels = save.progress.levels;
    const int row = std::min(levels, last_row);
    if (reason == Reason::nothing_done) {
        go_on_from(save.level, row);
        if (levels + 1 == save.unlocks.new_level)
            travel_.to_place = travel_.place;
        else
            save.level = save.progress.levels;
    } else if (reason == Reason::level_done && levels < save.unlocks.new_level) {
        travel_.place = data_.progress(save.level).place;
        save.level = save.progress.levels;
        travel_.row = row;
        travel_.to_place = place_after(row);
    } else {
        travel_.row = save.level;
        travel_.place = data_.progress(travel_.row).place;
        travel_.to_place = data_.progress(travel_.row).next;
        is_something_new_ = true;
    }
}

void WorldMap::find_krillin(Reason reason) {
    Save& save = tools_.saves.now();
    const auto level = static_cast<std::uint8_t>(save.progress.levels - first_level_of_second_story);
    const bool same_level = level == save.level2;
    const auto begin_row = [&](int row) {
        travel_.row = row;
        travel_.place = data_.progress(row).place;
        travel_.to_place = data_.progress(row).next;
    };
    if (reason == Reason::from_menu) {
        begin_row(save.level2);
        is_something_new_ = true;
    } else if (!same_level) {
        go_on_from(save.level2, level);
        save.level2 = level;
        if (reason == Reason::level_done) show_note(Note::saving);
    } else if (reason == Reason::nothing_done) {
        begin_row(level);
        if (level != 0) travel_.place = place_after(level);
    } else {
        constexpr int unlock_black_nimbus = 4;
        constexpr int unlock_ghost = 53;
        begin_row(++save.level2);
        is_something_new_ = true;
        Note note = Note::saving;
        if (save.level2 == 1) {
            save.store(unlock_black_nimbus);
            note = Note::black_nimbus;
        } else if (save.level2 == 11) {
            save.store(unlock_ghost);
            note = Note::ghost;
        }
        show_note(note);
    }
}

void WorldMap::show_note(Note note) {
    tools_.display.clear_pictures();
    note_ = std::make_shared<WaitingForNote>();
    tools_.stage.show_note(note, note_);
    tools_.sound.stop(song);
    state_ = State::note;
}

void WorldMap::draw_figure_on_map() { view_->draw({Part::next_place, Part::places, Part::figure}); }
void WorldMap::draw_with_name() { view_->draw({Part::next_place, Part::name, Part::places, Part::figure}); }

void WorldMap::open_free_map() {
    view_->set_name(data_.place(travel_.place).name);
    travel_.figure.stand_at(data_.place(travel_.place).at);
    view_->look_at_figure();
    view_->scroll();
    time_ = steps_to_fade;
    state_ = State::brighten;
}

void WorldMap::come_to_stand() {
    view_->set_name(data_.place(travel_.place).name);
    travel_.figure.stand_at(data_.place(travel_.place).at);
    view_->look_at_figure();
    view_->scroll();
    view_->let_figure_stand();
    if (shows_name_)
        draw_with_name();
    else
        draw_figure_on_map();
    state_ = State::stand;
}

// Whether the buttons name a direction. If there is a way, the figure goes there.
bool WorldMap::try_to_walk(const Input& input) {
    const auto heading = heading_of(input.held);
    if (!heading) return false;
    const MapWay* way = data_.way(travel_.place, *heading);
    if (way != nullptr && data_.is_story()) {
        const auto& closed = data_.progress(travel_.row).closed;
        if (std::ranges::find(closed, way->path) != closed.end()) way = nullptr;
    }
    way_ = way;
    if (way != nullptr) travel_.to_place = way->to;
    return true;
}

void WorldMap::begin_way() {
    const int steps_to_path = data_.is_story() ? 12 : 8;
    travel_.figure.start(data_.path(way_->path), way_->forward, data_.place(way_->to).at, steps_to_path);
    view_->let_figure_walk(way_->mirrored);
}

void WorldMap::stand(const Input& input) {
    if (input.pressed.has(Action::confirm)) {
        if (data_.has_choice(travel_.place, travel_.row)) {
            chooses_ = true;
            tools_.sound.start_effect(accept);
            state_ = State::open_choice;
        } else {
            tools_.stage.set_map_place(travel_.place);
            tools_.sound.start_effect(go);
            state_ = State::begin_leave;
        }
    } else if (try_to_walk(input)) {
        prepare_walk();
    } else if (input.pressed.has(Action::back)) {
        state_ = State::stand_quietly;
    } else if (input.pressed.has(Action::menu)) {
        state_ = State::begin_look;
    }
    view_->scroll();
    view_->draw({Part::next_place, Part::name, Part::places, Part::marks, Part::figure});
}

void WorldMap::prepare_walk() {
    if (way_ == nullptr) {
        tools_.sound.start_effect(no_way, true);
        return;
    }
    travel_.choice = 0;
    tools_.sound.start_effect(step_away);
    state_ = State::begin_walk;
}

// Without the name and the marks
void WorldMap::stand_quietly(const Input& input) {
    if (input.pressed.has(Action::confirm) || input.pressed.has(Action::back))
        state_ = State::stand;
    else if (try_to_walk(input))
        prepare_walk();
    else if (input.pressed.has(Action::menu))
        state_ = State::begin_look;
    draw_figure_on_map();
}

void WorldMap::look(const Input& input) {
    const int speed = input.held.has(Action::confirm) ? 4 : 2;
    const auto direction = [&](Action back, Action forth) { return (input.held.has(forth) ? speed : 0) - (input.held.has(back) ? speed : 0); };
    view_->look_around(direction(Action::left, Action::right), direction(Action::up, Action::down));
    if (input.pressed.has(Action::back) || input.pressed.has(Action::menu)) state_ = State::come_to_stand;
    view_->scroll();
    draw_figure_on_map();
}

void WorldMap::walk(const Input& input) {
    if (travel_.figure.step()) {
        travel_.place = *travel_.to_place;
        travel_.figure.stand_at(data_.place(travel_.place).at);
        if (try_to_walk(input) && way_ != nullptr) {
            travel_.choice = 0;
            state_ = State::walk;
            begin_way();
            tools_.sound.start_effect(step_away);
        } else {
            tools_.sound.start_effect(accept);
            state_ = State::arrive;
        }
    }
    view_->look_at_figure();
    view_->scroll();
    draw_figure_on_map();
}

void WorldMap::change_choice(int by) {
    const auto& names = data_.place(travel_.place).choices;
    const int choice = travel_.choice + by;
    if (choice < 0 || choice >= static_cast<int>(names.size())) return;
    travel_.choice = choice;
    view_->start_arrows();
    tools_.sound.start_effect(move_cursor);
    view_->set_name(names[static_cast<std::size_t>(choice)]);
}

void WorldMap::choose(const Input& input) {
    if (input.pressed.has(Action::confirm)) {
        tools_.stage.set_map_place(travel_.place);
        tools_.sound.start_effect(go);
        state_ = State::begin_leave;
    } else if (input.pressed.has(Action::back)) {
        tools_.sound.start_effect(cancel);
        state_ = State::close_choice;
    } else if (input.pressed.has(Action::left) && travel_.choice > 0) {
        change_choice(-1);
    } else if (input.pressed.has(Action::right)) {
        change_choice(1);
    }
    view_->draw({Part::next_place, Part::name, Part::places, Part::arrows, Part::figure});
}

// Which level of the story is played now, so that its end counts
void WorldMap::note_level() {
    Save& save = tools_.saves.now();
    const auto level = [&](int levels_done) { return static_cast<std::uint8_t>(data_.level_of(travel_.place, travel_.choice, levels_done)); };
    switch (data_.journey()) {
    case Journey::goku: {
        constexpr int first_scene_only = 1;
        save.level = level(save.progress.levels);
        save.unlocks.new_level = static_cast<std::uint8_t>(save.progress.levels + 1);
        if (travel_.place == first_scene_only) tools_.stage.forget_level();
        break;
    }
    case Journey::krillin: save.level2 = level(save.progress.levels - first_level_of_second_story); break;
    case Journey::free: tools_.stage.set_map_place(travel_.place); break;
    }
}

void WorldMap::start(const MapGoal& goal) {
    switch (goal.kind) {
    case MapGoal::Kind::scene: tools_.stage.start_scene(goal.number); break;
    case MapGoal::Kind::level: {
        const auto& scenes = data_.place(travel_.place).next_scenes;
        tools_.stage.start_level_from_map(goal.number, scenes[scenes.size() > 1 ? static_cast<std::size_t>(travel_.choice) : 0]);
        break;
    }
    case MapGoal::Kind::fight: tools_.stage.start_fight_from_map(goal.number, data_.is_story()); break;
    }
}

void WorldMap::leave() {
    note_level();
    tools_.display.end_effect();
    view_.reset();
    tools_.sprite_room.open(engine::SpriteRoom::Size::usual);
    tools_.sound.stop_player(song_player);
    start(data_.goal(travel_.place, travel_.row, travel_.choice));
}

// Until the figure stands on the map
void WorldMap::prepare(const Input& input) {
    switch (state_) {
    case State::note:
        if (note_->busy()) break;
        view_->set_up_screen();
        tools_.sound.stop_player(song_player);
        tools_.sound.start(song);
        state_ = State::load_pictures;
        break;
    case State::load_pictures:
        view_->load_pictures();
        if (!data_.is_story()) pulse_.emplace(tools_.palettes, view_->colours());
        state_ = State::load_sprites;
        break;
    case State::load_sprites:
        view_->load_sprites(0);
        state_ = State::load_more_sprites;
        break;
    case State::load_more_sprites:
        view_->load_sprites(1);
        state_ = State::choose_beginning;
        break;
    case State::choose_beginning:
        if (data_.is_story()) new_place_.emplace(tools_, data_, travel_, *view_, is_something_new_);
        state_ = data_.is_story() ? State::open_story : State::open;
        break;
    case State::open_story:
        if (new_place_->step(input)) break;
        shows_name_ = !new_place_->was_shown();
        pulse_.emplace(tools_.palettes, view_->colours());
        state_ = State::come_to_stand;
        break;
    case State::open: open_free_map(); break;
    case State::brighten:
        tools_.display.set_fade(--time_ * engine::Display::full / steps_to_fade);
        if (time_ == 0) {
            tools_.display.end_effect();
            state_ = State::come_to_stand;
        }
        draw_figure_on_map();
        break;
    default: break;
    }
}

void WorldMap::begin_look() {
    view_->stop_at_edges();
    draw_figure_on_map();
    state_ = State::look;
}

void WorldMap::set_off() {
    begin_way();
    view_->scroll();
    draw_figure_on_map();
    if (!data_.is_story()) view_->look_at_figure();
    state_ = State::walk;
}

void WorldMap::arrive() {
    view_->let_figure_stand();
    view_->scroll();
    draw_figure_on_map();
    state_ = State::come_to_stand;
}

void WorldMap::open_choice() {
    view_->start_arrows();
    view_->set_name(data_.place(travel_.place).choices[static_cast<std::size_t>(travel_.choice)]);
    draw_with_name();
    state_ = State::choose;
}

void WorldMap::close_choice() {
    chooses_ = false;
    view_->set_name(data_.place(travel_.place).name);
    draw_with_name();
    state_ = State::stand;
}

void WorldMap::turn_white() {
    if (state_ == State::begin_leave) {
        tools_.display.shade_layers(engine::Display::Shade::white, engine::Display::everything, 0);
        time_ = steps_to_fade;
        state_ = State::leave;
    } else {
        tools_.display.set_fade(engine::Display::full - --time_ * engine::Display::full / steps_to_fade);
        if (time_ == 0) {
            leave();
            return;
        }
    }
    if (chooses_) view_->draw({Part::arrows});
    draw_with_name();
}

bool WorldMap::step(const Input& input) {
    if (pulse_) pulse_->step();
    switch (state_) {
    case State::come_to_stand: come_to_stand(); break;
    case State::stand: stand(input); break;
    case State::stand_quietly: stand_quietly(input); break;
    case State::begin_look: begin_look(); break;
    case State::look: look(input); break;
    case State::begin_walk: set_off(); break;
    case State::walk: walk(input); break;
    case State::arrive: arrive(); break;
    case State::open_choice: open_choice(); break;
    case State::choose: choose(input); break;
    case State::close_choice: close_choice(); break;
    case State::begin_leave:
    case State::leave: turn_white(); break;
    default: prepare(input); break;
    }
    return true;
}

}  // namespace game
