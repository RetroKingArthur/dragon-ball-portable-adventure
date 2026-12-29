#include "Game/Menus/MenuPicture.hpp"

#include "Game/Scenes/PictureTrack.hpp"

namespace game {
namespace {

// Nothing goes on in a menu that a picture could wait for
class InMenu final : public ScenePicture::Scene {
public:
    int time() const override { return 0; }
    bool skipped() const override { return false; }
    void picture_is(ScenePicture::Status) override {}
};

}  // namespace

std::unique_ptr<Companion> open_menu_picture(const ScreenTools& tools, MenuPicture picture) {
    const char* const name = picture == MenuPicture::title ? "title" : picture == MenuPicture::options ? "options" : "long-choice";
    const engine::Json all = tools.assets.table("menus/pictures");
    const TimedPicture what = read_pictures(all[name]).front();
    tools.display.scroll(what.look.background, -what.x, -what.y);
    auto opened = tools.stage.open(std::make_unique<ScenePicture>(tools.assets, tools.display, std::make_unique<InMenu>(), what.look));
    if (!what.colours.empty()) tools.palettes.load_background(what.colours, what.first_colour);
    return opened;
}

}  // namespace game
