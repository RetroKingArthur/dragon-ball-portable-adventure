#include "Platform/PSP/Pictures/MenuPictures.hpp"

#include "Engine/Interfaces/Services.hpp"

#include <exception>
#include <stdexcept>

namespace platforms::psp {
namespace {

// At the beginning of the file: where each of its parts starts
struct Head {
    std::array<char, 4> letters;
    std::uint32_t version;
    std::array<std::uint32_t, 8> starts;
};
constexpr std::size_t icon_part = 1, background_part = 4;

}  // namespace

void MenuPictures::read(const std::string& program) {
    try {
        const auto file = engine::services().files->open(program);
        Head head{};
        file->read(0, {reinterpret_cast<std::uint8_t*>(&head), sizeof head});
        if (head.letters != std::array{'\0', 'P', 'B', 'P'}) throw std::runtime_error("this is no EBOOT.PBP");
        const auto take = [&](std::size_t part, Picture& to) {
            const std::uint32_t start = head.starts[part], end = head.starts[part + 1];
            if (end <= start || end - start > largest || end > file->size()) return;  // who reads past the end would wait for the memory stick
            file->read(start, std::span(to.room).first(end - start));
            to.size = end - start;
        };
        take(icon_part, icon_);
        take(background_part, background_);
    } catch (const std::exception& error) {
        engine::services().messages->note(std::string("no pictures for the saved games: ") + error.what());
    }
}

}  // namespace platforms::psp
