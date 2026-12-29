#pragma once
// The icon and the background that the menu of the PSP shows for this game. They are parts of the file that the PSP started, and the setup can put others there:
// so they are read from it, and the saved games show the same.
#include <array>
#include <cstdint>
#include <span>
#include <string>

namespace platforms::psp {

class MenuPictures {
public:
    static constexpr std::size_t largest = 64 * 1024;
    using Room = std::array<std::uint8_t, largest>;

    // The rooms have to stay
    MenuPictures(Room& icon, Room& background) : icon_{icon, 0}, background_{background, 0} {}

    void read(const std::string& program);  // a picture that cannot be read or is too large stays empty

    std::span<std::uint8_t> icon() const { return icon_.there(); }
    std::span<std::uint8_t> background() const { return background_.there(); }

private:
    struct Picture {
        Room& room;
        std::size_t size;
        std::span<std::uint8_t> there() const { return std::span(room).first(size); }
    };
    Picture icon_;
    Picture background_;
};

}  // namespace platforms::psp
