#include "Engine/Renderer/Sprites/SpriteList.hpp"

#include <cstdlib>

namespace engine {
namespace {

constexpr int screen_width = 240;
constexpr int screen_height = 160;

struct Size {
    int width;
    int height;
};

bool on_screen(int x, int y, Size size) { return x + size.width >= 0 && x <= screen_width && y + size.height >= 0 && y <= screen_height; }

constexpr SpriteList::Matrix unset{0x200, 0x200, 0x200, 0x200};

std::int16_t cut(int value) { return static_cast<std::int16_t>(value); }

// In 1/256 as well. The original gets 1/256 for a scale of nothing.
int inverse(int scale) { return scale == 0 ? 1 : cut(0x10000 / scale); }

}  // namespace

// Where the frame of a sprite is on the screen
struct SpriteList::Look {
    int x;
    int y;
    Size size;
    bool mirrored = false;
    bool upside_down = false;
};

void SpriteList::forget() {
    first_.fill(none);
    last_.fill(none);
    count_ = 0;
}

bool SpriteList::add(int order, const SpritePiece& piece) {
    if (count_ == room) return false;
    const auto row = static_cast<std::size_t>(order);
    list_[static_cast<std::size_t>(count_)] = {piece, none};
    if (first_[row] == none)
        first_[row] = count_;
    else
        list_[static_cast<std::size_t>(last_[row])].next = count_;
    last_[row] = count_++;
    return true;
}

SpriteList::Look SpriteList::look_of(const Sprite& sprite, const Frame& frame) {
    Look look{.x = sprite.x, .y = sprite.y, .size = {frame.width, frame.height}};
    if (sprite.turned) {
        if (sprite.double_area) {
            look.x -= frame.width / 2;
            look.y -= frame.height / 2;
            look.size = {frame.width * 2, frame.height * 2};
        }
        return look;
    }
    look.x -= sprite.mirrored ? frame.width - frame.middle_x : frame.middle_x;
    look.y -= sprite.upside_down ? frame.height - frame.middle_y : frame.middle_y;
    look.mirrored = sprite.mirrored != frame.mirrored;
    look.upside_down = sprite.upside_down != frame.upside_down;
    return look;
}

std::optional<int> SpriteList::show(const Sprite& sprite, bool piece_by_piece) {
    if (sprite.frame == Sprite::nothing) return {};
    const Frame& frame = data_.frame(sprite.animation.number, sprite.frame);
    const int count = static_cast<int>(frame.pieces.size());
    const Look look = look_of(sprite, frame);
    if (frame.width != 0 && !on_screen(look.x, look.y, look.size)) return count;

    for (const FramePiece& part : frame.pieces) {
        const Size size{part.width(), part.height()};
        const int x = look.x + (look.mirrored ? look.size.width - size.width - part.x : part.x);
        const int y = look.y + (look.upside_down ? look.size.height - size.height - part.y : part.y);
        if (piece_by_piece && !on_screen(x, y, size)) continue;
        // One sum of 16 bits with priority and palette in it, which matters when a sprite has got no room for its tiles
        const auto sum = static_cast<std::uint16_t>(static_cast<std::uint32_t>(part.tile + (sprite.priority << 10) + ((part.palette | sprite.palette) << 12)) +
                                                    ((sprite.place - sprite_tiles) >> 5));
        const SpritePiece piece{
            .shown = true,
            .x = x & 511,
            .y = y & 255,
            .shape = part.shape,
            .size = part.size,
            .kind = sprite.kind,
            .turned = sprite.turned,
            .double_area = sprite.turned && sprite.double_area,
            .matrix = sprite.turned ? sprite.matrix : 0,
            .mosaic = sprite.mosaic && !piece_by_piece,
            .mirrored = !sprite.turned && part.mirrored != look.mirrored,
            .upside_down = !sprite.turned && part.upside_down != look.upside_down,
            .tile = sum & 0x3ff,
            .priority = sum >> 10 & 3,
            .palette = sum >> 12,
        };
        if (!add(sprite.order, piece)) break;
    }
    return count;
}

void SpriteList::turn(Sprite& sprite, const SpriteTurn& how, Waves sine) {
    if (sprite.frame == Sprite::nothing) return;
    const Frame& frame = data_.frame(sprite.animation.number, sprite.frame);
    const int cos = sine[static_cast<std::size_t>((how.angle & 1023) + 256)] >> 6;
    const int sin = sine[static_cast<std::size_t>(how.angle & 1023)] >> 6;
    const int back_x = inverse(how.scale_x);
    const int back_y = inverse(how.scale_y);
    matrices_.at(static_cast<std::size_t>(sprite.matrix)) = {cut(cos * back_x >> 8), cut(sin * back_x >> 8), cut(-sin * back_y >> 8), cut(cos * back_y >> 8)};

    const int scale_x = std::abs(how.scale_x);
    const int scale_y = std::abs(how.scale_y);
    const int half_x = frame.width / 2;
    const int half_y = frame.height / 2;
    const int from_x = (how.scale_x > 0 ? frame.middle_x : frame.width - frame.middle_x) - half_x;
    const int from_y = (how.scale_y > 0 ? frame.middle_y : frame.height - frame.middle_y) - half_y;
    const int x = cut(cos * scale_x >> 8) * from_x + cut(-sin * scale_x >> 8) * from_y;
    const int y = cut(sin * scale_y >> 8) * from_x + cut(cos * scale_y >> 8) * from_y;
    sprite.x = cut(how.x - ((x + half_x * 256) >> 8));
    sprite.y = cut(how.y - ((y + half_y * 256) >> 8));
}

SpriteList::Kept SpriteList::keep(int order, int other) const {
    const auto row = [this](int number) -> Kept::Order {
        return {number, first_[static_cast<std::size_t>(number)], last_[static_cast<std::size_t>(number)]};
    };
    return {count_, {row(order), row(other)}};
}

void SpriteList::show_again(const Kept& kept) {
    for (const Kept::Order& order : kept.orders) {
        first_[static_cast<std::size_t>(order.number)] = order.first;
        last_[static_cast<std::size_t>(order.number)] = order.last;
    }
    count_ = kept.count;
}

void SpriteList::finish(Pause pause) {
    std::size_t to = 0;
    for (const int first : first_)
        for (int number = first; number != none && to < pieces_.size(); number = list_[static_cast<std::size_t>(number)].next)
            pieces_[to++] = list_[static_cast<std::size_t>(number)].piece;
    const auto count = static_cast<std::size_t>(count_);
    switch (pause) {
    case Pause::none: pause_room_ = 0; break;
    case Pause::begins:
        // The picture moves to the end of the list, behind everything that comes
        for (std::size_t back = 1; back <= count; ++back) pieces_[pieces_.size() - back] = pieces_[count - back];
        pause_room_ = room - count_;
        for (std::size_t i = 0; i < static_cast<std::size_t>(pause_room_); ++i) pieces_[i].shown = false;
        break;
    case Pause::goes_on:
        for (std::size_t i = count; i < static_cast<std::size_t>(pause_room_); ++i) pieces_[i].shown = false;
        break;
    }
    forget();
}

void SpriteList::begin_anew() {
    forget();
    pause_room_ = 0;
    clear();
}

void SpriteList::clear() {
    for (SpritePiece& piece : pieces_) piece.shown = false;
    matrices_.fill(unset);
}

}  // namespace engine
