#pragma once
// The window or screen of the machine: its size, and showing a finished picture. Who draws it: Renderer.hpp.
#include "Engine/Renderer/Frame/Frame.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace engine {

// How the picture of 240 x 160 fills a larger screen
enum class ScreenSize {
    sharp,      // every pixel as a square of whole pixels, with a border around it
    full,       // as high or wide as it goes, in its own proportions
    stretched,  // everything is filled
    crisp,      // as large as full; the pixels keep straight edges, where full is soft
};

// As the settings and the log call them
inline constexpr std::array<std::string_view, 4> screen_size_names{"sharp", "full", "stretched", "crisp"};
inline std::string_view name_of(ScreenSize size) { return screen_size_names.at(static_cast<std::size_t>(size)); }

// What lies over the enlarged picture, where that can be chosen
enum class PictureFilter {
    none,
    grid,  // fine dark lines between the pixels, as on a small screen of that time
};

inline constexpr std::array<std::string_view, 2> picture_filter_names{"none", "grid"};
inline std::string_view name_of(PictureFilter filter) { return picture_filter_names.at(static_cast<std::size_t>(filter)); }

// What is seen beside a picture that does not fill the screen
enum class Borders {
    black,
    glow,  // see BorderGlow
};

inline constexpr std::array<std::string_view, 2> borders_names{"black", "glow"};
inline std::string_view name_of(Borders borders) { return borders_names.at(static_cast<std::size_t>(borders)); }

class Screen {
public:
    virtual ~Screen() = default;
    // Called once before the first picture
    virtual void open(const char* title) = 0;
    virtual void set_size(ScreenSize size) = 0;
    // Until the player chooses another one
    virtual ScreenSize usual_size() const { return ScreenSize::full; }
    // Whether it has something of its own for this size
    virtual bool has_size(ScreenSize size) const { return size != ScreenSize::crisp; }
    virtual void set_borders(Borders) {}
    virtual bool has_filters() const { return false; }
    virtual void set_filter(PictureFilter) {}
    // Instead of a window
    virtual bool has_window() const { return false; }
    virtual void set_full(bool) {}
    virtual bool is_full() const { return false; }
    // Small lines in a corner of the picture from the next one on; empty: none
    virtual void set_text(std::string_view) {}
    // A small sign in the lower right corner: something is being saved
    virtual void show_saving(bool) {}
    // The picture has to stay as it is until the next one is shown: the machine may still be reading it
    virtual void show(const renderers::Pixels& picture) = 0;
    // The same for what the renderer of the machine's graphics chip has drawn last: it lies in the memory of the chip
    virtual void show_drawn() {}
};

}  // namespace engine
