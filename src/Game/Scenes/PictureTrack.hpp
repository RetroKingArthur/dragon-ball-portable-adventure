#pragma once
// Pictures of a scene that come one after the other, each at its time: on the same background, or two take turns, so that one can come while the one
// before it goes.
#include "Game/Scenes/SceneClock.hpp"
#include "Game/Scenes/ScenePicture.hpp"
#include "Game/Screens/Stage.hpp"

#include <memory>
#include <vector>

namespace game {

struct TimedPicture {
    int start = 0;
    int x = 0;
    int y = 0;
    ScenePicture::Look look;
    int first_colour = 0;
    std::vector<engine::Colour> colours;
};

// From the converted data
std::vector<TimedPicture> read_pictures(const engine::Json& list);

class PictureTrack {
public:
    using Status = ScenePicture::Status;

    // `on_top`: each comes in front of those that are there, and they have one status, which the last change decides
    enum class Kind { one, in_turn, on_top };
    // What happens to the effects before a new picture comes; some pictures want to keep them
    enum class Before { nothing, clear_unless_kept, clear };

    PictureTrack(const ScreenTools& tools, const SceneClock& clock, std::vector<TimedPicture> pictures, Kind kind, Before before = Before::nothing, bool brings_backdrop = false);

    // `later`: so many steps after its time
    bool is_time(int later = 0) const { return next_ < pictures_.size() && clock_.time() >= pictures_[next_].start + later; }
    // Of one that comes, whether it has come already or not
    int start(int number) const { return pictures_.at(static_cast<std::size_t>(number)).start; }
    int end(int number) const { return pictures_.at(static_cast<std::size_t>(number)).look.end; }
    // No, when those before are not gone yet
    bool has_room() const;
    void show_next();
    // Those that are there go at once
    void clear();
    // Again, for one that is there
    void load_colours(int number) const;
    // How many have come so far
    int count() const { return static_cast<int>(next_); }
    // Moving while one of them moves
    Status status() const;
    // How many are there and do not move
    int shown() const;
    int there() const;
    // Whether the one that came last has slid to its place
    bool newest_at_place() const;
    bool all_came() const { return next_ == pictures_.size(); }

private:
    const ScreenTools& tools_;
    const SceneClock& clock_;
    std::vector<TimedPicture> pictures_;
    Before before_;
    bool brings_backdrop_;  // otherwise the colour behind everything becomes black
    std::size_t next_ = 0;
    Kind kind_;
    struct Shown {
        std::shared_ptr<Status> status = std::make_shared<Status>(Status::gone);
        std::unique_ptr<Companion> picture;
        bool free() const { return !picture || !picture->running(); }
    };
    std::vector<Shown> shown_;
};

// What a picture needs to know of the scene
std::unique_ptr<ScenePicture::Scene> scene_for_picture(const SceneClock& clock, std::shared_ptr<ScenePicture::Status> status);

}  // namespace game
