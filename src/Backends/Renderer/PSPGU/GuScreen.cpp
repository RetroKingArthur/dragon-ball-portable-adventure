#include "Backends/Renderer/PSPGU/GuScreen.hpp"

#include "Engine/Renderer/Overlays/BorderGlow.hpp"
#include "Engine/Renderer/Overlays/SavingSign.hpp"

#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspge.h>
#include <pspgu.h>
#include <pspkernel.h>

#include <algorithm>

namespace platforms::psp {
namespace {

constexpr int width = 480;
constexpr std::uintptr_t past_the_cache = 0x40000000;

alignas(64) std::array<std::byte, ChipCanvas::room_for_commands> commands;

struct Corner {
    std::uint16_t u, v;
    std::int16_t x, y, z;
};
constexpr int corner_kind = GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D;

Corner corner(int u, int v, int x, int y) {
    return {static_cast<std::uint16_t>(u), static_cast<std::uint16_t>(v), static_cast<std::int16_t>(x), static_cast<std::int16_t>(y), 0};
}

void draw_rectangle(const Corner& from, const Corner& to) {
    auto* const corners = static_cast<Corner*>(sceGuGetMemory(2 * sizeof(Corner)));
    corners[0] = from;
    corners[1] = to;
    sceGuDrawArray(GU_SPRITES, corner_kind, 2, nullptr, corners);
}

// Behind the canvas in the memory of the chip: for what is needed only while one picture is drawn
constexpr std::uint32_t workshop = GuScreen::place_for_canvas + ChipCanvas::size();

// The letters of the PSPSDK, straight into one of the two pictures
void write(std::string_view rest, std::uint8_t* where) {
    pspDebugScreenSetBase(reinterpret_cast<u32*>(reinterpret_cast<std::uintptr_t>(where) | past_the_cache));
    for (int line = 0; !rest.empty(); ++line) {
        const std::string_view text = rest.substr(0, rest.find('\n'));
        rest.remove_prefix(std::min(text.size() + 1, rest.size()));
        pspDebugScreenSetXY(0, line);
        pspDebugScreenPrintData(text.data(), static_cast<int>(text.size()));
    }
}

}  // namespace

std::uint8_t* GuScreen::memory_of(int which) { return static_cast<std::uint8_t*>(sceGeEdramGetAddr()) + static_cast<std::uint32_t>(which) * picture_bytes; }

// A list of commands can end with a number. Zero says nothing, the others which of the pictures is finished.
void GuScreen::chip_is_done(int number) {
    if (number == 0) return;
    sceDisplaySetFrameBuf(memory_of(number - 1), stride, PSP_DISPLAY_PIXEL_FORMAT_5551, PSP_DISPLAY_SETBUF_NEXTFRAME);
}

void GuScreen::open(const char*) {
    sceGuInit();
    sceGuSetCallback(GU_CALLBACK_FINISH, chip_is_done);
    set_up();
    sceGuStart(GU_DIRECT, commands.data());
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    pspDebugScreenInitEx(memory_of(0), PSP_DISPLAY_PIXEL_FORMAT_5551, 0);
    pspDebugScreenEnableBackColor(1);
}

void GuScreen::set_up() {
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceGuStart(GU_DIRECT, commands.data());
    sceGuDrawBuffer(GU_PSM_5551, reinterpret_cast<void*>(static_cast<std::uint32_t>(drawn_) * picture_bytes), stride);
    sceGuDispBuffer(width, height, reinterpret_cast<void*>(static_cast<std::uint32_t>(last_drawn()) * picture_bytes), stride);
    sceGuOffset(2048 - width / 2, 2048 - height / 2);
    sceGuViewport(2048, 2048, width, height);
    sceGuScissor(0, 0, width, height);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_BLEND);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuClearColor(0);
    const ScePspIMatrix4 dots{{-4, 0, -3, 1}, {2, -2, 3, -1}, {-3, 1, -4, 0}, {3, -1, 2, -2}};
    sceGuSetDither(&dots);
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    cleared_ = pictures;
}

void GuScreen::wait_for_chip() const { sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE); }

void GuScreen::wake_up() {
    set_up();
    sceGuDisplay(GU_TRUE);
}

void GuScreen::set_size(engine::ScreenSize size) {
    size_ = size;
    cleared_ = pictures;
}

void GuScreen::set_borders(engine::Borders borders) {
    borders_ = borders;
    cleared_ = pictures;
}

// The lists are only handed over when they are complete: otherwise the chip has to be told about every single command
void GuScreen::show(const renderers::Pixels& picture) {
    sceKernelDcacheWritebackRange(picture.data(), sizeof picture);
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceGuStart(GU_SEND, commands.data());
    enlarge(picture.data(), renderers::screen_width);
    finish();
}

void GuScreen::begin_drawing(const void* picture) {
    drawn_picture_ = picture;
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceGuStart(GU_SEND, commands.data());
}

void GuScreen::show_drawn() {
    enlarge(drawn_picture_, ChipCanvas::row);
    finish();
}

void GuScreen::draw_on_screen() {
    sceGuDrawBufferList(GU_PSM_5551, reinterpret_cast<void*>(static_cast<std::uint32_t>(drawn_) * picture_bytes), stride);
    sceGuScissor(0, 0, width, height);
}

// The chip makes it as glow_of() does, only that it goes down in two steps and mixes four pixels in each
void GuScreen::draw_glow(const void* picture, int row) {
    using namespace renderers;
    constexpr int row_here = 64, half_width = 4 * border_glow::width, half_height = 4 * border_glow::height;
    constexpr std::uint32_t half = workshop, small = half + row_here * half_height * 2;
    const auto draw_into = [](std::uint32_t place, int wide, int high) {
        sceGuDrawBufferList(GU_PSM_5551, reinterpret_cast<void*>(place), row_here);
        sceGuScissor(0, 0, wide, high);
    };
    const auto read_from = [](std::uint32_t place, int wide, int high) {
        sceGuTexImage(0, wide, high, row_here, static_cast<const std::uint8_t*>(sceGeEdramGetAddr()) + place);
        sceGuTexSync();
        sceGuTexFlush();
    };
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    draw_into(half, half_width, half_height);
    sceGuTexImage(0, 256, 256, row, picture);
    sceGuTexFlush();
    draw_rectangle(corner(0, 0, 0, 0), corner(screen_width, screen_height, half_width, half_height));
    draw_into(small, border_glow::width, border_glow::height);
    read_from(half, 64, 64);
    draw_rectangle(corner(0, 0, 0, 0), corner(half_width, half_height, border_glow::width, border_glow::height));

    draw_on_screen();
    read_from(small, 16, 16);
    constexpr unsigned grey = border_glow::brightness;
    sceGuColor(0xff000000 | grey << 16 | grey << 8 | grey);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGB);
    sceGuEnable(GU_DITHER);  // so few dark colours would be seen as stripes
    draw_rectangle(corner(1, 1, 0, 0), corner(border_glow::width - 1, border_glow::height - 1, width, height));  // not from its edge, where nothing is beside it
    sceGuDisable(GU_DITHER);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
}

// Every pixel becomes a block of whole pixels, three high, and that is made smaller to the height of the screen: only what lies on an edge is mixed. In four parts, one
// after the other in the same place: the chip can neither draw nor read all of it at once, and its memory is small.
void GuScreen::draw_crisp(const void* picture, int row, Crisp how) {
    constexpr int parts = 4;
    constexpr int part = renderers::screen_width / parts;
    const int wide = how.times_wide * part;
    constexpr int high = 3 * renderers::screen_height;
    constexpr int part_row = 192;
    constexpr std::uint32_t place = workshop;
    static_assert(place + part_row * high * 2 <= 2 * 1024 * 1024);
    const int on_screen = how.part_on_screen;
    const int left = (width - parts * on_screen) / 2;

    for (int i = 0; i < parts; ++i) {
        sceGuDrawBufferList(GU_PSM_5551, reinterpret_cast<void*>(place), part_row);
        sceGuScissor(0, 0, wide, high);
        sceGuTexImage(0, 256, 256, row, picture);
        sceGuTexFlush();
        sceGuTexFilter(GU_NEAREST, GU_NEAREST);
        draw_rectangle(corner(i * part, 0, 0, 0), corner((i + 1) * part, renderers::screen_height, wide, high));

        draw_on_screen();
        sceGuTexImage(0, 256, 512, part_row, static_cast<const std::uint8_t*>(sceGeEdramGetAddr()) + place);
        sceGuTexSync();
        sceGuTexFlush();
        sceGuTexFilter(GU_LINEAR, GU_LINEAR);
        constexpr int halves = 2;  // narrow ones are read faster
        auto* const small = static_cast<Corner*>(sceGuGetMemory(2 * halves * sizeof(Corner)));
        for (int k = 0; k < halves; ++k) {
            const int x = left + i * on_screen;
            small[2 * k] = corner(k * wide / halves, 0, x + k * on_screen / halves, 0);
            small[2 * k + 1] = corner((k + 1) * wide / halves, high, x + (k + 1) * on_screen / halves, height);
        }
        sceGuDrawArray(GU_SPRITES, corner_kind, 2 * halves, nullptr, small);
    }
}

void GuScreen::enlarge(const void* picture, int row) {
    const int wide = size_ == engine::ScreenSize::sharp ? renderers::screen_width : height * renderers::screen_width / renderers::screen_height;
    const int high = size_ == engine::ScreenSize::sharp ? renderers::screen_height : height;
    const int left = (width - wide) / 2;
    const int top = (height - high) / 2;

    sceGuEnable(GU_SCISSOR_TEST);
    draw_on_screen();
    sceGuEnable(GU_TEXTURE_2D);
    if (cleared_ != 0) {
        --cleared_;
        sceGuClearColor(0);
        sceGuClear(GU_COLOR_BUFFER_BIT);
    }
    sceGuTexMode(GU_PSM_5551, 0, 0, GU_FALSE);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    if (borders_ == engine::Borders::glow && size_ != engine::ScreenSize::stretched) draw_glow(picture, row);
    // Nothing is rounded here: 30 become 17, or stay as they are
    if (size_ == engine::ScreenSize::crisp) return draw_crisp(picture, row, {.times_wide = 3, .part_on_screen = 102});
    if (size_ == engine::ScreenSize::stretched) return draw_crisp(picture, row, {.times_wide = 2, .part_on_screen = 120});
    sceGuTexImage(0, 256, 256, row, picture);
    sceGuTexFlush();
    const int filter = size_ == engine::ScreenSize::sharp ? GU_NEAREST : GU_LINEAR;
    sceGuTexFilter(filter, filter);
    // In strips: the chip reads the picture faster from its small memory for pixels
    constexpr int strip = 48;
    constexpr int strips = renderers::screen_width / strip;
    auto* const corners = static_cast<Corner*>(sceGuGetMemory(2 * strips * sizeof(Corner)));
    for (int i = 0; i < strips; ++i) {
        const auto x = [&](int number) { return static_cast<std::int16_t>(left + wide * number / strips); };
        corners[2 * i] = {static_cast<std::uint16_t>(i * strip), 0, x(i), static_cast<std::int16_t>(top), 0};
        corners[2 * i + 1] = {static_cast<std::uint16_t>((i + 1) * strip), renderers::screen_height, x(i + 1), static_cast<std::int16_t>(top + high), 0};
    }
    sceGuDrawArray(GU_SPRITES, corner_kind, 2 * strips, nullptr, corners);
}

void GuScreen::draw_sign() {
    using namespace renderers::saving_sign;
    constexpr int left = width - renderers::saving_sign::width - 6, top = height - renderers::saving_sign::height - 6;
    struct Edge {
        std::uint16_t colour;
        std::int16_t x, y, z;
    };
    constexpr std::size_t most = 100;
    auto* const edges = static_cast<Edge*>(sceGuGetMemory(2 * most * sizeof(Edge)));
    int used = 0;
    for_each_piece([&](int x, int y, int wide, bool is_bright) {
        const std::uint16_t grey = is_bright ? bright >> 3 : 0;
        const auto colour = static_cast<std::uint16_t>(0x8000 | grey << 10 | grey << 5 | grey);
        const auto edge = [&](int right, int down) { return Edge{colour, static_cast<std::int16_t>(left + x + right), static_cast<std::int16_t>(top + y + down), 0}; };
        edges[used++] = edge(0, 0);
        edges[used++] = edge(wide, 1);
    });
    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_SPRITES, GU_COLOR_5551 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, used, nullptr, edges);
    sceGuEnable(GU_TEXTURE_2D);
    cleared_ = pictures;  // it can lie on the border
}

void GuScreen::finish() {
    if (shows_saving_) draw_sign();
    const int number = drawn_ + 1;
    if (text_.empty()) {
        sceGuFinishId(static_cast<unsigned>(number));
        sceGuSendList(GU_TAIL, commands.data(), nullptr);
    } else {  // it comes on top, so the chip has to be finished first
        sceGuFinish();
        sceGuSendList(GU_TAIL, commands.data(), nullptr);
        sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
        write(text_, memory_of(drawn_));
        cleared_ = pictures;
        chip_is_done(number);
    }
    drawn_ = (drawn_ + 1) % pictures;
}

void GuScreen::write_over(std::string_view text) {
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    write(text, memory_of(last_drawn()));
    cleared_ = pictures;
}

}  // namespace platforms::psp
