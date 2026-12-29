#include "Game/WorldMap/MapView.hpp"

#include <algorithm>

namespace game {
namespace {

constexpr int land = 0;
constexpr int middle_layer = 1;
constexpr int paths = 2;
constexpr int cell_size = 8;
constexpr MapPoint half_screen{120, 80};
constexpr MapPoint most_scroll{240, 160};
// The tiles of the paths come behind those of the land
constexpr int tiles_before_paths = 0x120;
constexpr int bytes_of_tile = 32;

engine::AnimationName read_name(const engine::Json& pair) {
    return {static_cast<std::uint16_t>(pair.list().at(0).whole()), static_cast<std::uint8_t>(pair.list().at(1).whole())};
}

MapPoint operator+(MapPoint a, MapPoint b) { return {a.x + b.x, a.y + b.y}; }
MapPoint operator-(MapPoint a, MapPoint b) { return {a.x - b.x, a.y - b.y}; }

}  // namespace

MapView::MapView(const ScreenTools& tools, const MapData& data, const MapTravel& travel) : tools_(tools), data_(data), travel_(travel) {
    const engine::Json table = tools.assets.table("world-map");
    const engine::Json& looks = table["figures"][data.journey() == Journey::krillin ? "krillin" : "goku"];
    figure_stands_ = read_name(looks["stands"]);
    figure_walks_ = read_name(looks["walks"]);
    constexpr int off_the_screen = -64;
    constexpr int last_level_without_colours = 5;
    const auto& list = table["sprites"].list();
    for (std::size_t i = 0; i < count; ++i) {
        engine::Sprite& sprite = sprites_[i];
        sprite.animation = {static_cast<std::uint16_t>(list.at(i)["animation"].whole()), static_cast<std::uint8_t>(list.at(i)["variant"].whole())};
        sprite.palette = list.at(i)["palette"].whole();
        sprite.x = sprite.y = off_the_screen;
        sprite.order = 16;
        sprite.priority = 2;
        sprite.kind = engine::Sprite::Kind::see_through;
        tiles_.push_back(list.at(i)["tiles"].whole());
    }
    sprites_[figure].animation = figure_stands_;
    sprites_[figure].order = 13;
    // At the beginning the figure has the colours of another animation
    sprites_[figure].keeps_colours = tools.saves.now().progress.levels <= last_level_without_colours;
    sprites_[unknown].order = 12;
    for (const std::size_t arrow : {left_arrow, right_arrow}) {
        sprites_[arrow].order = 7;
        sprites_[arrow].priority = 0;
        sprites_[arrow].x = arrow == left_arrow ? 20 : 220;
        sprites_[arrow].y = 140;
    }
    sprites_[name].order = 10;
    sprites_[name].x = 120;
    sprites_[name].y = 140;
    sprites_[flash_over_place].order = 15;
    for (std::size_t i = first_mark; i < first_mark_frame; ++i) sprites_[i].order = 14;
    for (std::size_t i = first_mark_frame; i < colours_only; ++i) sprites_[i].order = 15;
}

MapView::~MapView() {
    for (const engine::Sprite& sprite : sprites_)
        if (sprite.place != 0) tools_.sprite_room.give_back(sprite.place);
}

void MapView::set_up_screen() {
    engine::Display& display = tools_.display;
    tools_.sprite_room.open(engine::SpriteRoom::Size::everything);
    display.begin_with_sprites(false);
    display.place(land, {.tiles = 0, .map = 31, .priority = 3});
    display.place(middle_layer, {.tiles = 2, .map = 30, .priority = 3});
    display.place(paths, {.tiles = 1, .map = 29, .priority = 2});
    for (int background = 0; background < 4; ++background) display.scroll(background, 0, 0);
    display.shade_layers(engine::Display::Shade::white, engine::Display::everything, engine::Display::full);
}

void MapView::load_pictures() {
    engine::Display& display = tools_.display;
    display.forget_calls_in_blank();
    set_up_screen();
    for (int background = 0; background < backgrounds; ++background) display.show_background(background, true);
    display.clear_pictures();
    land_ = tools_.assets.picture("world-map/land");
    middle_ = tools_.assets.picture("world-map/middle");
    const std::string paths_name = data_.journey() == Journey::goku ? "world-map/paths-goku" : "world-map/paths-krillin";
    paths_ = tools_.assets.picture(paths_name);
    paths_.move_tiles(tiles_before_paths);
    // When the screen jumps away from the lower edge of the map, one more row is seen for a moment: the last one again
    const auto add_row = [](engine::Picture& picture) {
        const std::vector<std::uint16_t> last(picture.map.end() - picture.width, picture.map.end());
        ++picture.height;
        picture.map.insert(picture.map.end(), last.begin(), last.end());
    };
    add_row(land_);
    add_row(middle_);
    add_row(paths_);
    display.load_tiles(land, land_.tiles, 0);
    display.load_tiles(middle_layer, middle_.tiles, 0);
    display.load_tiles(paths, paths_.tiles, tiles_before_paths * bytes_of_tile);
    tools_.palettes.load_background(land_.colours, 0);
    shown_cell_.reset();
}

void MapView::load_sprites(int half) {
    constexpr std::size_t in_first_half = 20;
    const std::size_t end = half == 0 ? in_first_half : count;
    for (std::size_t i = half == 0 ? 0 : in_first_half; i < end; ++i) {
        sprites_[i].place = tools_.sprite_room.take(tiles_[i]);
        if (i != colours_only || sprites_[figure].keeps_colours) tools_.animator.step(sprites_[i]);
    }
}

void MapView::look_at(MapPoint middle) { scroll_ = middle - half_screen; }

void MapView::look_around(int right, int down) {
    scroll_ = scroll_ + MapPoint{right, down};
    stop_at_edges();
}

void MapView::stop_at_edges() { scroll_ = scroll_now(); }

MapPoint MapView::middle() const { return scroll_ + half_screen; }

MapPoint MapView::scroll_now() const { return {std::clamp(scroll_.x, 0, most_scroll.x), std::clamp(scroll_.y, 0, most_scroll.y)}; }

void MapView::scroll() {
    const MapPoint now = scroll_now();
    for (int background = 0; background < backgrounds; ++background) tools_.display.scroll(background, now.x % cell_size, now.y % cell_size);
    tools_.display.call_in_blank([this] { draw_pictures(); });
}

void MapView::draw_pictures() {
    const MapPoint now = scroll_now();
    const MapPoint cell{now.x / cell_size, now.y / cell_size};
    if (!shown_cell_ || shown_cell_->x != cell.x || shown_cell_->y != cell.y) {
        shown_cell_ = cell;
        tools_.display.show_part(land_, land, cell.x, cell.y);
        tools_.display.show_part(middle_, middle_layer, cell.x, cell.y);
        tools_.display.show_part(paths_, paths, cell.x, cell.y);
        if (data_.is_story()) hide_closed_paths(cell);
    }
    if (data_.is_story()) move_windows();
}

void MapView::hide_closed_paths(MapPoint first_cell) {
    for (const int number : data_.progress(travel_.row).closed)
        for (const MapBox& cover : data_.path(number).covers) {
            const int left = std::max(cover.left / cell_size - first_cell.x, 0);
            const int top = std::max(cover.top / cell_size - first_cell.y, 0);
            const int right = std::min(cover.right / cell_size - first_cell.x, engine::Display::columns_of_part);
            const int bottom = std::min(cover.bottom / cell_size - first_cell.y, engine::Display::rows_of_part);
            if (left < right && top < bottom) tools_.display.fill_map(paths, left, top, right - left, bottom - top, tiles_before_paths);
        }
}

// Always, although the windows are only open while a new path is shown
void MapView::move_windows() {
    if (!travel_.to_place) return;
    const MapWay* way = data_.way(travel_.place, *travel_.to_place);
    if (way == nullptr) return;
    constexpr int right_edge = 248;
    constexpr int bottom_edge = 168;
    const MapPoint now = scroll_now();
    int number = 0;
    for (const MapBox& cover : data_.path(way->path).covers)
        tools_.display.move_window(number++, std::max(cover.left - now.x, 0), std::max(cover.top - now.y, 0), std::min(cover.right - now.x, right_edge),
                                   std::min(cover.bottom - now.y, bottom_edge));
}

void MapView::animate(engine::Sprite& sprite) {
    if (!tools_.animator.step(sprite)) sprite.running = engine::Sprite{}.running;
}

void MapView::show(engine::Sprite& sprite, MapPoint at) {
    const MapPoint place = at - scroll_now();
    sprite.x = static_cast<std::int16_t>(place.x);
    sprite.y = static_cast<std::int16_t>(place.y);
    tools_.sprites.show(sprite);
}

void MapView::set_name(engine::AnimationName text) {
    sprites_[name].animation = text;
    tools_.animator.step(sprites_[name]);
}

void MapView::let_figure_walk(bool mirrored) {
    sprites_[figure].mirrored = mirrored;
    if (figure_is_walking_) return;
    sprites_[figure].animation = figure_walks_;
    tools_.animator.step(sprites_[figure]);
    figure_is_walking_ = true;
}

void MapView::let_figure_stand() {
    if (!figure_is_walking_) return;
    sprites_[figure].animation = figure_stands_;
    sprites_[figure].mirrored = false;
    tools_.animator.step(sprites_[figure]);
    figure_is_walking_ = false;
}

void MapView::start_arrows() {
    arrows_are_on_ = true;
    arrow_steps_ = 0;
}

void MapView::draw(std::initializer_list<Part> parts) {
    for (const Part part : parts) switch (part) {
        case Part::next_place:
            if (!data_.is_story()) break;
            if (const auto next = data_.progress(travel_.row).next) {
                show_place(*next);
                show_lower_part(*next);
            }
            break;
        case Part::name: tools_.sprites.show(sprites_[name]); break;
        case Part::places: show_places(); break;
        case Part::marks: show_marks(); break;
        case Part::arrows: show_arrows(); break;
        case Part::path: show_path(); break;
        case Part::figure:
            animate(sprites_[figure]);
            show(sprites_[figure], travel_.figure.at());
            break;
        case Part::unknown_place:
            animate(sprites_[unknown]);
            if (travel_.to_place) show(sprites_[unknown], data_.place(*travel_.to_place).at);
            break;
        case Part::fallen_place: show(sprites_[unknown], data_.place(*travel_.to_place).at + MapPoint{0, fall_}); break;
        }
}

void MapView::show_place(int number) { show(sprites_[data_.place(number).sprite], data_.place(number).at); }

void MapView::show_lower_part(int number) {
    if (data_.place(number).sprite == two_parts) show(sprites_[lower_part], data_.place(number).at + MapPoint{-3, 10});
}

void MapView::show_places() {
    const auto is_known = [&](int number) {
        const auto& shown = data_.progress(travel_.row).shown;
        return std::ranges::find(shown, number) != shown.end();
    };
    for (int number = 0; number < static_cast<int>(data_.places().size()); ++number) {
        if (data_.is_story() && is_known(number)) {
            show_lower_part(number);
            show_place(number);
        } else if (data_.place(number).ways.empty()) {
            continue;  // not on this journey
        } else if (!data_.is_story()) {
            show_place(number);
            show_lower_part(number);
        } else if (data_.progress(travel_.row).next != number) {
            show(sprites_[unknown], data_.place(number).at);
        }
    }
}

// What can be done at the place: one or two marks above the figure
void MapView::show_marks() {
    constexpr MapPoint distance{24, 26};
    if (data_.is_story() && data_.progress(travel_.row).next == travel_.place) return;
    int shown = 0;
    for (const int mark : data_.place(travel_.place).marks) {
        const MapPoint at = travel_.figure.at() + MapPoint{shown == 0 ? -distance.x : distance.x, -distance.y};
        for (const std::size_t number : {first_mark + static_cast<std::size_t>(mark), first_mark_frame + static_cast<std::size_t>(shown)}) {
            animate(sprites_[number]);
            show(sprites_[number], at);
        }
        ++shown;
    }
}

void MapView::show_arrows() {
    constexpr int steps_to_blink = 30;
    if (++arrow_steps_ >= steps_to_blink) {
        arrow_steps_ = 0;
        arrows_are_on_ = !arrows_are_on_;
    }
    if (!arrows_are_on_) return;
    const auto show_arrow = [&](std::size_t arrow) {
        animate(sprites_[arrow]);
        tools_.sprites.show(sprites_[arrow]);
    };
    if (travel_.choice > 0) show_arrow(left_arrow);
    if (travel_.choice + 1 < static_cast<int>(data_.place(travel_.place).choices.size())) show_arrow(right_arrow);
}

void MapView::show_path() {
    for (int i = drawn_path_.first; i <= drawn_path_.last; ++i) show(sprites_[dot], drawn_path_.path->points.at(static_cast<std::size_t>(i)));
}

void MapView::hide_new_path() {
    constexpr int all_but_the_paths = 0b11011;
    tools_.display.open_two_windows(all_but_the_paths);
}

void MapView::stop_hiding() { tools_.display.close_window(); }

void MapView::begin_to_uncover() {
    tools_.display.mix_sprites(1 << land | 1 << middle_layer | 1 << paths, {0, engine::Display::full});
    for (engine::Sprite& sprite : sprites_) sprite.kind = engine::Sprite::Kind::normal;
    const std::size_t place = data_.place(*travel_.to_place).sprite;
    sprites_[place].kind = engine::Sprite::Kind::see_through;
    if (place == two_parts) sprites_[lower_part].kind = engine::Sprite::Kind::see_through;
}

void MapView::uncover(int steps) {
    constexpr int all_steps = 40;
    const int seen = steps * engine::Display::full / all_steps;
    tools_.display.set_mix({seen, engine::Display::full - seen});
}

bool MapView::draw_flash() {
    const bool goes_on = tools_.animator.step(sprites_[flash_over_place]);
    if (!goes_on) sprites_[flash_over_place].running = engine::Sprite{}.running;
    show(sprites_[flash_over_place], data_.place(*travel_.to_place).at);
    return !goes_on;
}

}  // namespace game
