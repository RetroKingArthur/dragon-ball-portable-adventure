#include "Game/Scenes/PictureTrack.hpp"

#include <algorithm>
#include <map>

namespace game {
namespace {

ScenePicture::Move read_move(const engine::Json& entry) {
    using enum ScenePicture::Way;
    static const std::map<std::string, ScenePicture::Way> ways{
        {"at once", at_once},         {"shade", shade},           {"mix", mix},           {"lines up", lines_up}, {"lines down", lines_down},
        {"slide right", slide_right}, {"slide left", slide_left}, {"slide down", slide_down}, {"slide up", slide_up},
    };
    const ScenePicture::Way way = ways.at(entry["way"].text());
    if (way == at_once) return {};
    return {way, entry["from"].whole(), entry["to"].whole(), entry["speed"].whole()};
}

class TrackScene final : public ScenePicture::Scene {
public:
    TrackScene(const SceneClock& clock, std::shared_ptr<ScenePicture::Status> status) : clock_(clock), status_(std::move(status)) {}
    int time() const override { return clock_.time(); }
    bool skipped() const override { return clock_.skipped(); }
    void picture_is(ScenePicture::Status status) override {
        if (status_) *status_ = status;
    }

private:
    const SceneClock& clock_;
    std::shared_ptr<ScenePicture::Status> status_;
};

}  // namespace

std::vector<TimedPicture> read_pictures(const engine::Json& list) {
    std::vector<TimedPicture> pictures;
    for (const engine::Json& entry : list.list()) {
        const auto pair = [&](const char* name, std::size_t part) { return entry[name].list().at(part).whole(); };
        pictures.push_back({.start = entry["start"].whole(),
                            .x = pair("place", 0),
                            .y = pair("place", 1),
                            .look = {.picture = entry["picture"].text(),
                                     .background = entry["background"].whole(),
                                     .place = {.tiles = entry["tiles_block"].whole(), .map = entry["map_block"].whole(), .priority = entry["priority"].whole(), .wide = true},
                                     .columns = pair("size", 0),
                                     .rows = pair("size", 1),
                                     .mirrored = entry["mirrored"].yes(),
                                     .coming = read_move(entry["coming"]),
                                     .going = read_move(entry["going"]),
                                     .effect_layers = entry["effect_layers"].whole(),
                                     .keeps_effects = entry["keeps_effects"].yes(),
                                     .end = entry["end"].whole(),
                                     .hides_background = entry["hides_background"].yes()},
                            .first_colour = entry["first_colour"].whole(),
                            .colours = engine::read_colours(entry["colours"])});
    }
    return pictures;
}

PictureTrack::PictureTrack(const ScreenTools& tools, const SceneClock& clock, std::vector<TimedPicture> pictures, Kind kind, Before before, bool brings_backdrop)
    : tools_(tools), clock_(clock), pictures_(std::move(pictures)), before_(before), brings_backdrop_(brings_backdrop), kind_(kind), shown_(kind == Kind::in_turn ? 2 : 1) {}

bool PictureTrack::has_room() const { return kind_ == Kind::on_top || std::ranges::any_of(shown_, &Shown::free); }

void PictureTrack::show_next() {
    if (kind_ == Kind::on_top && next_ != 0) shown_.push_back({shown_.front().status, nullptr});
    const auto free = std::ranges::find_if(shown_, &Shown::free);
    const TimedPicture& picture = pictures_[next_++];
    if (before_ == Before::clear_unless_kept && picture.look.keeps_effects)
        tools_.display.clear_windows();
    else if (before_ != Before::nothing)
        tools_.display.clear_effects();
    free->picture = tools_.stage.open(std::make_unique<ScenePicture>(tools_.assets, tools_.display, scene_for_picture(clock_, free->status), picture.look));
    tools_.display.scroll(picture.look.background, -picture.x, -picture.y);
    tools_.palettes.load_background(picture.colours, picture.first_colour);
    if (!brings_backdrop_) tools_.display.set_backdrop_black();
}

void PictureTrack::clear() {
    for (Shown& shown : shown_) shown.picture.reset();
}

void PictureTrack::load_colours(int number) const {
    const TimedPicture& picture = pictures_.at(static_cast<std::size_t>(number));
    tools_.palettes.load_background(picture.colours, picture.first_colour);
}

PictureTrack::Status PictureTrack::status() const {
    const auto any = [this](Status status) { return std::ranges::any_of(shown_, [status](const Shown& shown) { return *shown.status == status; }); };
    return any(Status::moving) ? Status::moving : any(Status::shown) ? Status::shown : Status::gone;
}

bool PictureTrack::newest_at_place() const {
    if (next_ == 0) return false;
    const ScenePicture::Look& look = pictures_[next_ - 1].look;
    const bool slides = look.coming.way == ScenePicture::Way::slide_left || look.coming.way == ScenePicture::Way::slide_right;
    return slides && tools_.display.scroll_x(look.background) == -look.coming.to;
}

int PictureTrack::shown() const {
    return static_cast<int>(std::ranges::count_if(shown_, [](const Shown& shown) { return *shown.status == Status::shown; }));
}

int PictureTrack::there() const {
    return static_cast<int>(std::ranges::count_if(shown_, [](const Shown& shown) { return *shown.status != Status::gone; }));
}

std::unique_ptr<ScenePicture::Scene> scene_for_picture(const SceneClock& clock, std::shared_ptr<ScenePicture::Status> status) {
    return std::make_unique<TrackScene>(clock, std::move(status));
}

}  // namespace game
