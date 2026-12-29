#pragma once
// A page with lines to choose from.
#include "Game/Network/Pages/NetworkPage.hpp"

namespace game {

class ListPage : public NetworkPage {
public:
    void write(MenuPanel& panel) const override;
    MenuPlace ball() const override;
    Next step(const Input& input) override;

protected:
    using Line = LineList::Line;

    using NetworkPage::NetworkPage;
    ListPage(const ScreenTools& tools, std::string title) : NetworkPage(tools), title_(std::move(title)) {}

    void set_lines(std::vector<Line> lines) { lines_.take(std::move(lines), {.first_y = 77, .distance = 13, .seen = 5, .value_x = text_end, .value_end = text_end}); }
    bool is_empty() const { return lines_.empty(); }
    virtual Next choose(std::size_t line) = 0;

private:
    std::string title_;
    LineList lines_;
};

}  // namespace game
