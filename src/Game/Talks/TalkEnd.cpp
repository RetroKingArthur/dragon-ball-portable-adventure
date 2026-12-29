#include "Game/Talks/TalkEnd.hpp"

#include <array>

namespace game {

void leave_after_talk(Surroundings& around, const TalkScript& script) {
    around.leave_level();
    if (!script.saves) return around.begin_scene(script.next_scene);
    constexpr int map_of_texts = 6, rows = 32;
    constexpr int level = 15;
    const ScreenTools& tools = around.tools();
    for (int row = 0; row < rows; ++row) tools.display.show_cells_in(map_of_texts, row, std::array<std::uint16_t, 32>{});
    around.save().level = level;
    tools.stage.show_note(Note::saving, [&around, next = script.next_scene] { around.begin_scene(next); });
}

}  // namespace game
