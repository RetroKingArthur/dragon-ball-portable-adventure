#pragma once
// One page of the network mode on the blue panel: a list, a text, the lobby. Each one knows which comes next.
#include "Game/Menus/LineList.hpp"
#include "Game/Menus/MenuLayout.hpp"
#include "Game/Menus/MenuPanel.hpp"
#include "Game/Menus/MenuSprites.hpp"
#include "Game/Network/NetworkPlay.hpp"
#include "Game/Screens/Stage.hpp"
#include "Game/Texts/OwnWords.hpp"

#include <memory>
#include <optional>

namespace game {

class NetworkPage {
public:
    struct Next {
        enum class What : std::uint8_t { stays, looks_different, other_page, main_menu, match };
        What what = What::stays;
        std::unique_ptr<NetworkPage> page;
    };

    explicit NetworkPage(const ScreenTools& tools) : tools_(tools), network_(*tools.network) {}
    NetworkPage(const NetworkPage&) = delete;
    NetworkPage& operator=(const NetworkPage&) = delete;
    virtual ~NetworkPage() = default;

    virtual void write(MenuPanel& panel) const = 0;
    // Where the ball is that shows what is chosen, or that something goes on
    virtual MenuPlace ball() const = 0;
    virtual Next step(const Input& input) = 0;

protected:
    static constexpr int ball_x = 40;
    static constexpr int text_x = LineList::text_x;
    static constexpr int text_end = 209;
    static constexpr int middle = 120;
    static constexpr MenuPlace ball_below{middle, 136};  // of a page without anything to choose
    static void write_in_middle(MenuPanel& panel, std::string_view text, int y, MenuPanel::Look look = MenuPanel::Look::other);
    std::string word(std::string_view english) const { return std::string(tools_.words(english)); }  // in the player's language

    void sound(int number) const { tools_.sound.start(number); }
    // Closes what was open here
    Next go_back() const;
    static Next stay() { return {}; }
    static Next look_different() { return {.what = Next::What::looks_different, .page = nullptr}; }
    static Next go_to(std::unique_ptr<NetworkPage> page) { return {.what = Next::What::other_page, .page = std::move(page)}; }

    const ScreenTools& tools_;
    NetworkPlay& network_;
};

// What has been chosen so far
struct NetworkPlan {
    NetworkPlay::Way way = NetworkPlay::Way::same_network;
    bool opens_game = false;
};

}  // namespace game
