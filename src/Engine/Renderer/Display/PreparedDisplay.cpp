#include "Engine/Renderer/Display/PreparedDisplay.hpp"

#include "Engine/Core/Maths/Numbers.hpp"

#include <array>
#include <memory>
#include <vector>

namespace engine {

void PreparedDisplay::show_part(const Picture& picture, int background, int column, int row) {
    const int until_edge = std::min(columns_of_part, picture.width - column);
    for (int y = 0; y < rows_of_part; ++y) {
        const std::uint32_t to = cell_of(background, 0, y);
        const auto cells = std::span(picture.map).subspan(static_cast<std::size_t>((row + y) * picture.width), static_cast<std::size_t>(picture.width));
        const auto copy = [&](int from, int count, int to_column) {
            const auto part = cells.subspan(static_cast<std::size_t>(from), static_cast<std::size_t>(count));
            shown_.load_cells(part, to + static_cast<std::uint32_t>(to_column) * 2);
        };
        copy(column, until_edge, 0);
        if (until_edge < columns_of_part) copy(0, columns_of_part - until_edge, until_edge);
    }
}

std::function<void()> PreparedDisplay::keep() {
    struct Kept {
        ScreenSetup setup;
        std::vector<std::uint8_t> pictures;
        std::array<Colour, 256> background_colours, sprite_colours;
    };
    const PreparedPicture& now = prepared_;
    const auto& shown = shown_.memory().pictures;
    auto kept = std::make_shared<Kept>(Kept{now.setup, {shown.begin(), shown.begin() + ScreenMemory::backgrounds_size}, now.background_colours, now.sprite_colours});
    return [this, kept] {
        setup().scrolls = kept->setup.scrolls;
        shown_.load(kept->pictures, 0);
        restore({kept->setup.shown, kept->setup.backgrounds});
        prepared_.background_colours = kept->background_colours;
        prepared_.sprite_colours = kept->sprite_colours;
        prepared_.colours_have_changed();
    };
}

void PreparedDisplay::begin_single_background() {
    setup().shown = {.layers = 1, .tiles_in_rows = true};
    of(0) = {.map = 31};
    for (int background = 0; background < 4; ++background) scroll(background, 0, 0);
    shown_.fill(0, 0, ScreenMemory::backgrounds_size + ScreenMemory::sprites_size);
    clear_colours();
}

void PreparedDisplay::place_turned(int background, Place place, bool anew) {
    setup().shown.mode = 1;
    show_background(background, true);
    of(background) = {.priority = byte(place.priority), .tiles = byte(place.tiles), .map = byte(place.map), .all_colours = true, .wide = true};
    if (!anew) return;
    wipe_map(background);
}

void PreparedDisplay::open_window(const Window& window) {
    const auto seen = [](Window::Seen what) { return byte(what.layers | (what.effects ? ScreenSetup::effects : 0)); };
    setup().shown.windows[0] = true;
    setup().windows[0] = {.left = above(window.left, window.right), .right = byte(window.right), .top = above(window.top, window.bottom), .bottom = byte(window.bottom), .seen = seen(window.inside)};
    setup().windows[1].seen = 0;
    setup().seen_outside = seen(window.outside);
    setup().seen_in_sprites = 0;
}

void PreparedDisplay::show(const Picture& picture, int background, int palette) {
    shown_.load(picture.tiles, tiles_of(background));
    if (maps_wait())
        let_map_wait(background, picture.width, {reinterpret_cast<const std::uint8_t*>(picture.map.data()), picture.map.size() * 2});
    else
        show_map(picture, background);

    if (!picture.colours.empty()) palettes_.load_background(picture.colours, palette * 16);
}

// The hardware has a map in parts of 32 x 32 tiles
void PreparedDisplay::show_map(const Picture& picture, int background) {
    constexpr int part = 32;
    const int parts_in_row = of(background).wide ? 2 : 1;
    for (int y = 0; y < picture.height; ++y)
        for (int x = 0; x < picture.width; x += part) {
            const auto row = std::span(picture.map).subspan(static_cast<std::size_t>(y * picture.width + x), static_cast<std::size_t>(std::min(part, picture.width - x)));
            shown_.load_cells(row,
                            cell_of(background, 0, y % part) + static_cast<std::uint32_t>(y / part * parts_in_row + x / part) * ScreenMemory::map_size);
        }
}

void PreparedDisplay::clear_colours() {
    prepared_.background_colours.fill(0);
    prepared_.sprite_colours.fill(0);
    prepared_.colours_have_changed();
}

void PreparedDisplay::let_lines_scroll_x(int background) { prepared_.lines.aim(Moves::scroll_x, background); }

void PreparedDisplay::scroll_x_by_line(int background, std::span<const std::uint16_t, lines> places) {
    let_lines_scroll_x(background);
    use_lines();
    fill_lines(LinesOf::next_picture, places);
}

void PreparedDisplay::set_mix_by_line(std::span<const Mix, lines> mixes) {
    prepared_.lines.aim(Moves::mix);
    use_lines();
    std::ranges::transform(mixes, prepared_.lines.now().begin(), [](Mix mix) { return static_cast<std::uint16_t>(mix.front | mix.behind << 8); });
}

// The window has another left and right edge in each line
void PreparedDisplay::show_circle(Circle circle, Window::Seen inside, Window::Seen outside) {
    open_window({.bottom = lines, .inside = inside, .outside = outside});
    setup().windows[1] = {.seen = setup().windows[1].seen};
    prepared_.lines.aim(Moves::window_edges);
    use_lines();
    std::array<std::uint16_t, 2 * lines> edges{};
    const auto inside_screen = [](int x) { return std::clamp(x, 0, renderers::screen_width); };
    for (int line = std::max(circle.y - circle.radius, 0); line < std::min(circle.y + circle.radius, static_cast<int>(lines)); ++line) {
        const int away = line - circle.y;
        const int half = static_cast<int>(square_root(static_cast<std::uint32_t>(circle.radius * circle.radius - away * away)));
        edges[static_cast<std::size_t>(line)] = static_cast<std::uint16_t>(inside_screen(circle.x - half) << 8 | inside_screen(circle.x + half));
    }
    std::ranges::copy(edges, prepared_.lines.now().begin());
}

void PreparedDisplay::begin_effect(const Effect& what, bool keeps_others) {
    Effect& now = setup().effect;
    if (!keeps_others) {
        setup().shown.windows = {};
        choose({});
        setup().windows[0].seen = setup().windows[1].seen = 0;
        setup().seen_outside = setup().seen_in_sprites = 0;
    }
    setup().shown.windows[0] = true;
    setup().windows[0] = {.left = 0, .right = renderers::screen_width, .top = 0, .bottom = renderers::screen_height, .seen = byte(setup().windows[0].seen | seen_everywhere)};
    now.kind |= what.kind;
    now.front |= what.front;
    now.behind |= what.behind;
    setup().seen_outside |= all_layers;
}

void PreparedDisplay::load_tiles(int background, std::span<const std::uint8_t> tiles, int first) {
    shown_.load(tiles, tiles_of(background) + static_cast<std::uint32_t>(first));
}

void PreparedDisplay::show_rows(const Picture& picture, int background, int row, int rows, int to_x, int to_y) {
    const auto width = static_cast<std::size_t>(picture.width);
    for (int y = 0; y < rows; ++y) {
        const auto cells = std::span(picture.map).subspan(static_cast<std::size_t>(row + y) * width, width);
        shown_.load_cells(cells,
                        map_of(background) + static_cast<std::uint32_t>((to_y + y) * 64 + to_x * 2));
    }
}

void PreparedDisplay::fill_map(int background, int column, int row, int columns, int rows, int cell) {
    for (int y = row; y < row + rows; ++y) shown_.fill(cell_of(background, column, y), static_cast<std::uint16_t>(cell),
                                                                          static_cast<std::uint32_t>(columns) * 2);
}

void PreparedDisplay::show_cells(int background, int column, int row, std::span<const std::uint16_t> cells) {
    shown_.load_cells(cells, cell_of(background, column, row));
}

void PreparedDisplay::show_cells_in(int map, int row, std::span<const std::uint16_t> cells) {
    constexpr std::uint32_t row_size = 64;
    shown_.load_cells(cells, static_cast<std::uint32_t>(map) * ScreenMemory::map_size + static_cast<std::uint32_t>(row) * row_size);
}

void PreparedDisplay::begin_with_turned() {
    setup().shown = {.mode = 1, .layers = 0x7 | ScreenSetup::sprites, .windows = {true, false}, .tiles_in_rows = true};
}

void PreparedDisplay::load_turned_tiles(int background, std::span<const std::uint8_t> tiles, std::span<const Colour> colours) {
    copies_.add({tiles, tiles_of(background)});
    palettes_.load_background(colours, 0);
}

void PreparedDisplay::turn(int background, const Turn& turn) {
    const auto step = [](int value) { return static_cast<std::int16_t>(value); };
    setup().turned[static_cast<std::size_t>(background - 2)] = {step(turn.x_by_pixel), step(turn.x_by_line), step(turn.y_by_pixel), step(turn.y_by_line), turn.x, turn.y};
}

void PreparedDisplay::wipe_map(int background) {
    clear_later(background, {.right = AreaToClear::to_the_end, .bottom = 64});
    wipe_first_tile(background);
}

void PreparedDisplay::wipe_rows(int background, int row, int rows, int columns) {
    // In the original a whole row has one cell more than there are
    clear_later(background, {.top = byte(row), .right = byte(columns == columns_of_screen ? columns : columns - 1), .bottom = byte(row + rows - 1)});
}

void PreparedDisplay::place(int background, Place place) {
    of(background) = {.priority = byte(place.priority), .tiles = byte(place.tiles), .map = byte(place.map), .wide = place.wide, .high = place.high};
}

void PreparedDisplay::set_backdrop(int colour) {
    prepared_.background_colours[0] = static_cast<Colour>(colour);
    prepared_.new_background_colours = true;
}

void PreparedDisplay::scroll(int background, int x, int y) {
    scroll_x(background, x);
    scroll_y(background, y);
}

void PreparedDisplay::begin_with_sprites(bool first_background) {
    setup().shown = {.layers = static_cast<std::uint8_t>(ScreenSetup::sprites | (first_background ? 1 : 0)), .tiles_in_rows = true};
}

void PreparedDisplay::show_background(int background, bool on) {
    std::uint8_t& layers = setup().shown.layers;
    layers = byte(on ? layers | 1 << background : layers & ~(1 << background));
}

void PreparedDisplay::restore(const Setting& setting) {
    setup().shown = setting.shown;
    setup().backgrounds = setting.places;
}

void PreparedDisplay::show_sprites() {
    setup().shown.layers |= ScreenSetup::sprites;
    setup().shown.tiles_in_rows = true;
}

void PreparedDisplay::clear_effects() {
    clear_windows();
    choose({});
    set_mix({});
}

void PreparedDisplay::begin_without_effects() {
    set_windows({}, seen_everywhere);
    setup().seen_in_sprites = seen_everywhere;
    setup().effect = {};
}

void PreparedDisplay::begin_squares(int backgrounds, int size) {
    set_squares(size);
    for (int i = 0; i < 4; ++i)
        if ((backgrounds >> i & 1) != 0) of(i).squares = true;
}

void PreparedDisplay::end_squares(int backgrounds) {
    set_squares(1);
    for (int i = 0; i < 4; ++i)
        if ((backgrounds >> i & 1) != 0) of(i).squares = false;
}

void PreparedDisplay::clear_windows() {
    hide_windows();
    set_windows({.seen = all_layers}, all_layers);
    setup().seen_in_sprites = 0;
}

void PreparedDisplay::close_window() {
    hide_windows();
    set_windows({}, 0);
    setup().seen_in_sprites = 0;
}

void PreparedDisplay::show_lines(int top, int bottom, Effects effects) {
    auto& [first, second] = setup().windows;
    setup().shown.windows[0] = true;
    if (effects == Effects::everywhere) setup().shown.windows[1] = true;
    first = {.left = 0, .right = 255, .top = above(top, bottom), .bottom = byte(bottom), .seen = effects == Effects::nowhere ? all_layers : seen_everywhere};
    second = whole_screen;
    second.seen = effects == Effects::nowhere ? 0 : ScreenSetup::effects;
    setup().seen_outside = setup().seen_in_sprites = 0;
}

void PreparedDisplay::open_bars(int height, InBars seen) {
    setup().shown.windows = {true, true};
    // The first one is what lies outside of these lines
    setup().windows[0].left = 0;
    setup().windows[0].right = 255;
    setup().windows[1] = whole_screen;
    set_bars(height);
    show_in_bars(seen);
}

void PreparedDisplay::set_bars(int height) {
    setup().windows[0].top = above(lines - height, height);
    setup().windows[0].bottom = byte(height);
}

void PreparedDisplay::show_in_bars(InBars seen) {
    constexpr std::array<std::uint8_t, 4> layers_of{0, 1, 0x11, 0x21};
    setup().windows[0].seen = layers_of[static_cast<std::size_t>(seen)];
    setup().windows[1].seen = seen_everywhere;
    setup().seen_outside = setup().seen_in_sprites = 1;
}

void PreparedDisplay::open_two_windows(int layers_inside) {
    setup().shown.windows = {true, true};
    const std::uint8_t seen = byte(layers_inside | ScreenSetup::effects);
    setup().windows = {{{.seen = seen}, {.seen = seen}}};
    setup().seen_outside = seen_everywhere;
    setup().seen_in_sprites = 0;
}

void PreparedDisplay::move_window(int number, int left, int top, int right, int bottom) {
    ScreenSetup::Window& window = setup().windows[static_cast<std::size_t>(number)];
    window = {.left = above(left, right), .right = byte(right), .top = above(top, bottom), .bottom = byte(bottom), .seen = window.seen};
}

void PreparedDisplay::show_effect_in(const std::array<std::optional<Rectangle>, 2>& where) {
    setup().seen_outside = all_layers;
    setup().seen_in_sprites = 0;
    for (int number = 0; number < 2; ++number) {
        const std::optional<Rectangle>& one = where[static_cast<std::size_t>(number)];
        const Rectangle place = one.value_or(Rectangle{});
        move_window(number, place.left, place.top, place.right, place.bottom);
        setup().windows[static_cast<std::size_t>(number)].seen = seen_everywhere;
        setup().shown.windows[static_cast<std::size_t>(number)] = one.has_value();
    }
}

void PreparedDisplay::clear() {
    clear_pictures();
    constexpr std::array<Colour, 512> black_ones{};
    shown_.load_colours(black_ones, 0);
}

void PreparedDisplay::begin_fade(Shade shade, int sixteenths, int layers, bool keeps_others) {
    begin_effect({.kind = kind_of(shade), .front = byte(layers)}, keeps_others);
    set_fade(sixteenths);
}

void PreparedDisplay::begin_mix(int front, int behind, Mix mix, bool keeps_others) {
    begin_effect({.kind = Effect::mix, .front = byte(front), .behind = byte(behind)}, keeps_others);
    set_mix(mix);
}

void PreparedDisplay::mix_layers(int front, int behind, Mix mix) {
    effect({.kind = Effect::mix, .front = byte(front), .behind = byte(behind)}, 0);
    set_mix(mix);
}

void PreparedDisplay::mix_sprites(int behind, Mix mix) {
    effect({.behind = byte(behind)}, 0);
    set_mix(mix);
}

void PreparedDisplay::fill_lines(LinesOf picture, std::span<const std::uint16_t, lines> places) {
    LineValues& all = prepared_.lines;
    std::ranges::copy(places, all.tables[picture == LinesOf::next_picture ? all.current : all.shown].begin());
}

void PreparedDisplay::end_lines() {
    prepared_.lines.moves = Moves::nothing;
    prepared_.lines.each_line = false;
}

void PreparedDisplay::shade(Shade shade, int layers, int sixteenths) {
    choose({.kind = kind_of(shade), .front = byte(layers)});
    set_fade(sixteenths);
}

void PreparedDisplay::shade_and_mix_sprites(Shade shade, int layers, int sixteenths, int behind, Mix mix) {
    effect({.kind = kind_of(shade), .front = byte(layers), .behind = byte(behind)}, sixteenths);
    set_mix(mix);
}

void PreparedDisplay::end_shade() {
    stop_effect();
    set_fade(0);
}

void PreparedDisplay::let_effects_everywhere() {
    setup().windows[0].seen |= ScreenSetup::effects;
    setup().seen_outside |= ScreenSetup::effects;
}

void PreparedDisplay::set_mix(Mix mix) {
    setup().effect.part_in_front = byte(mix.front);
    setup().effect.part_behind = above(mix.behind, mix.front);
}

void PreparedDisplay::let_map_wait(int background, int width, std::span<const std::uint8_t> bytes) {
    maps_.add(background, map_of(background), width, bytes);
}

void PreparedDisplay::set_windows(ScreenSetup::Window first, std::uint8_t outside) {
    setup().windows = {first, {}};
    setup().seen_outside = outside;
}

void PreparedDisplay::clear_later(int background, AreaToClear area) {
    prepared_.clear_values[static_cast<std::size_t>(background)] = 0;
    prepared_.areas_to_clear[static_cast<std::size_t>(background)] = area;
}

void PreparedDisplay::choose(const Effect& what) {
    Effect& now = setup().effect;
    now.kind = what.kind;
    now.front = what.front;
    now.behind = what.behind;
}

void PreparedDisplay::effect(Effect what, int strength) {
    what.strength = static_cast<std::uint16_t>(strength);
    setup().effect = what;
}

}  // namespace engine
