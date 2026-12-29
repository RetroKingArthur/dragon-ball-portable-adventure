#pragma once
// What is on the screen: turns the setup that a step has prepared, the tiles, the colours and the list of sprites into the picture that our renderers draw.
#include "Engine/Renderer/Display/ScreenMemory.hpp"
#include "Engine/Renderer/Display/ScreenSetup.hpp"
#include "Engine/Renderer/Frame/Frame.hpp"

#include <array>
#include <vector>

namespace engine {

class ShownPicture final : public renderers::FrameSource {
public:
    void reset();

    // From now on the picture is put together like this
    void show(const ScreenSetup& setup) { setup_ = setup; }
    // Something changes from line to line; the table has to stay. The first value is for the first line and counts at once
    void begin_lines(const LineValues& values);
    void end_lines() { line_values_ = first_line_value_ = nullptr; }
    void repeat_lines();  // from the first one, for the same picture once more
    void take_line_value(LineValues::Moves what, int background, std::uint16_t value);
    // 1 to 16 pixels, at once
    void set_squares(int size) { squares_ = size; }

    // `to`: the place in the memory for pictures; `size` in bytes
    void load(std::span<const std::uint8_t> from, std::uint32_t to);
    void load_cells(std::span<const std::uint16_t> from, std::uint32_t to) { load({reinterpret_cast<const std::uint8_t*>(from.data()), from.size_bytes()}, to); }
    void fill(std::uint32_t to, std::uint16_t value, std::uint32_t size);
    // `first`: of 512, the backgrounds have the first half
    void load_colours(std::span<const Colour> from, int first);
    void show_sprites(const SpriteList& sprites);
    ScreenMemory& memory() { return memory_; }

    const renderers::Frame& line(int y) override;
    renderers::PictureMemory tile_memory() override { return {memory_.pictures, changed_}; }

private:
    void read_sprites();
    void describe();
    void describe_moved();
    void describe_background(int number);
    void describe_windows();
    void describe_effect();

    void mark_changed(std::uint32_t from, std::uint32_t size);

    ScreenMemory memory_;
    std::array<std::uint32_t, sizeof(ScreenMemory::pictures) / renderers::PictureMemory::part / 32> changed_{};
    ScreenSetup setup_;
    int squares_ = 1;
    const std::uint16_t* line_values_ = nullptr;  // the next one
    const std::uint16_t* first_line_value_ = nullptr;
    LineValues::Moves lines_move_ = LineValues::Moves::nothing;
    int lines_background_ = 0;
    std::array<std::array<std::int32_t, 2>, 2> turned_{};  // where the turned backgrounds are in this line
    renderers::Frame picture_;
    std::vector<renderers::Sprite> sprites_;
};

}  // namespace engine
