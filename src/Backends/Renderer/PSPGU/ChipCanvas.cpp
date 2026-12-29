#include "Backends/Renderer/PSPGU/ChipCanvas.hpp"

#include <pspge.h>
#include <pspgu.h>
#include <pspkernel.h>

#include <algorithm>

namespace platforms::psp {

using renderers::Colour;
using renderers::TileDepth;
using renderers::chip::Corner;
using renderers::chip::Paint;
using renderers::chip::Rect;
using renderers::chip::Texture;
using renderers::chip::TurnedCorner;

namespace {

constexpr int marked = 0xff;  // the chip keeps the mark in the bit of the picture that is no colour

void turn_on(int what, bool on) {
    if (on)
        sceGuEnable(what);
    else
        sceGuDisable(what);
}

}  // namespace

std::span<std::byte> ChipCanvas::memory(std::size_t size) {
    constexpr std::size_t line = 64;  // of the cache; nobody else may have a part of one
    size = (size + line - 1) / line * line;
    memory_.push_back(std::make_unique<std::byte[]>(size + line));
    const auto start = (reinterpret_cast<std::uintptr_t>(memory_.back().get()) + line - 1) / line * line;
    sceKernelDcacheWritebackInvalidateRange(reinterpret_cast<void*>(start), size);
    constexpr std::uintptr_t past_the_cache = 0x40000000;
    return {reinterpret_cast<std::byte*>(start | past_the_cache), size};
}

const void* ChipCanvas::picture() const { return static_cast<const std::uint8_t*>(sceGeEdramGetAddr()) + place_; }

void ChipCanvas::begin() {
    sceGuDrawBufferList(GU_PSM_5551, reinterpret_cast<void*>(place_), row);
    sceGuDepthBuffer(reinterpret_cast<void*>(place_ + bytes), row);
    sceGuDepthRange(0, 0xffff);
    sceGuEnable(GU_SCISSOR_TEST);  // the library remembers it for each kind of list, and leaves out the areas otherwise
    sceGuEnable(GU_ALPHA_TEST);
    sceGuAlphaFunc(GU_GREATER, 0, 0xff);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuDisable(GU_CULL_FACE);
    fresh_ = true;
    mixed_.begin();
}

void ChipCanvas::end() {
    for (const int what : {GU_ALPHA_TEST, GU_STENCIL_TEST, GU_DEPTH_TEST, GU_BLEND}) sceGuDisable(what);
    sceGuPixelMask(0);
}

// What enlarges the picture afterwards and the largest single step still have to fit
bool ChipCanvas::is_full() { return sceGuCheckList() > room_for_commands - 4096; }

void ChipCanvas::clear_depth() {
    set_area({});
    sceGuClearDepth(0);
    sceGuClear(GU_DEPTH_BUFFER_BIT);
}

void ChipCanvas::set_area(const Rect& area) { sceGuScissor(area.left, area.top, area.right - area.left, area.bottom - area.top); }

void ChipCanvas::fill(Colour colour, bool is_marked) {
    if (is_full()) return;
    unsigned wide = 0;
    for (int i = 0; i < 3; ++i) {
        const unsigned part = colour >> (5 * i) & 31u;
        wide |= (part << 3 | part >> 2) << (8 * i);
    }
    sceGuClearColor(wide);
    sceGuClearStencil(is_marked ? 1 : 0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_STENCIL_BUFFER_BIT);
}

void ChipCanvas::use(const Paint& paint) {
    if (is_full()) return;
    if (fresh_ || paint.texture != now_.texture) use_texture(paint.texture);
    use_palette(paint);
    if (fresh_ || paint.where != now_.where || paint.mark != now_.mark) use_marks(paint);
    if (fresh_ || paint.depth != now_.depth) use_depth(paint.depth);
    now_ = paint;
    fresh_ = false;
}

void ChipCanvas::use_palette(const Paint& paint) {
    const bool parts_change = paint.mixed && (paint.part_in_front != now_.part_in_front || paint.part_behind != now_.part_behind);
    const bool all_new = fresh_ || paint.mixed != now_.mixed || parts_change;
    if (all_new || paint.part_of_palette != now_.part_of_palette || paint.texture.depth != now_.texture.depth)
        sceGuClutMode(paint.mixed ? GU_PSM_8888 : GU_PSM_5551, 0, 0xff, paint.texture.depth == TileDepth::sixteen_colours ? static_cast<unsigned>(paint.part_of_palette) : 0);
    if (all_new || paint.palette != now_.palette) {
        constexpr int in_block = 32;  // bytes
        if (paint.mixed)
            sceGuClutLoad(256 * 4 / in_block, mixed_.palette(paint.palette, paint.part_in_front, paint.part_behind));
        else
            sceGuClutLoad(256 * 2 / in_block, paint.palette);
    }
    if (!all_new) return;
    turn_on(GU_BLEND, paint.mixed);
    constexpr unsigned all_of_it = 0xffffff;  // the palette has its part already
    if (paint.mixed) sceGuBlendFunc(GU_ADD, GU_FIX, GU_FIX, all_of_it, MixedPalettes::factor_behind(paint.part_behind) * 0x010101);
}

void ChipCanvas::use_texture(const Texture& texture) {
    if (fresh_ || texture.depth != now_.texture.depth) {
        constexpr int in_blocks = 1;
        sceGuTexMode(texture.depth == TileDepth::all_colours ? GU_PSM_T8 : GU_PSM_T4, 0, 0, in_blocks);
    }
    sceGuTexImage(0, texture.width, texture.height, texture.row, texture.pixels);
    const int wrap = texture.begins_again ? GU_REPEAT : GU_CLAMP;
    if (fresh_ || texture.begins_again != now_.texture.begins_again) sceGuTexWrap(wrap, wrap);
    sceGuTexFlush();
}

void ChipCanvas::use_marks(const Paint& paint) {
    const bool needed = paint.where != Paint::Where::everywhere || paint.mark != Paint::Mark::keep;
    turn_on(GU_STENCIL_TEST, needed);
    if (!needed) return;
    sceGuStencilFunc(paint.where == Paint::Where::everywhere ? GU_ALWAYS : paint.where == Paint::Where::marked ? GU_EQUAL : GU_NOTEQUAL, marked, 0xff);
    sceGuStencilOp(GU_KEEP, GU_KEEP, paint.mark == Paint::Mark::keep ? GU_KEEP : paint.mark == Paint::Mark::set ? GU_REPLACE : GU_ZERO);
}

void ChipCanvas::use_depth(Paint::Depth depth) {
    turn_on(GU_DEPTH_TEST, depth != Paint::Depth::ignore);
    const bool writes = depth == Paint::Depth::only_write;
    sceGuDepthFunc(writes ? GU_ALWAYS : GU_EQUAL);  // who comes later is further in front
    sceGuDepthMask(writes ? GU_FALSE : GU_TRUE);
    sceGuPixelMask(writes ? 0xffffffff : 0);
}

void ChipCanvas::draw(std::span<const Corner> rectangles) {
    if (!rectangles.empty() && !is_full()) sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, static_cast<int>(rectangles.size()), nullptr, rectangles.data());
}

void ChipCanvas::draw_turned(std::span<const TurnedCorner> fan) {
    if (is_full()) return;
    auto* const corners = static_cast<TurnedCorner*>(sceGuGetMemory(static_cast<int>(fan.size_bytes())));
    std::ranges::copy(fan, corners);
    sceGuDrawArray(GU_TRIANGLE_FAN, GU_TEXTURE_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_2D, static_cast<int>(fan.size()), nullptr, corners);
}

}  // namespace platforms::psp
