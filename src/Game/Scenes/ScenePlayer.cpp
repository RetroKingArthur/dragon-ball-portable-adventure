#include "Game/Scenes/ScenePlayer.hpp"

#include "Game/Opening/Logos.hpp"
#include "Game/Opening/Opening.hpp"
#include "Game/Parts.hpp"
#include "Game/Scenes/Announcement.hpp"
#include "Game/Scenes/Kamehameha.hpp"
#include "Game/Scenes/SceneRun.hpp"
#include "Game/Scenes/Scripts/Scripts.hpp"
#include "Game/Scenes/StoryScene.hpp"
#include "Game/Talks/Talk.hpp"
#include "Game/Talks/TalkSkip.hpp"

namespace game {
namespace {

constexpr int logos = 0;
constexpr int kamehameha = 2;
constexpr int only_bars = 43;
constexpr int opening = 77;
constexpr int cannot_be_skipped = 84;

}  // namespace

class ScenePlayer::Clock final : public SceneClock {
public:
    Clock(const Parts& parts, std::shared_ptr<Course> course) : parts_(parts), course_(std::move(course)) {}
    int time() const override { return course_->clock; }
    void set_time(int time) override { course_->clock = time; }
    bool skipped() const override { return parts_.played.state.scene_skipped != 0; }

private:
    const Parts& parts_;
    std::shared_ptr<Course> course_;
};

class ScenePlayer::Host final : public SceneHost {
public:
    explicit Host(ScenePlayer& scenes) : scenes_(scenes) {}
    bool start(int scene) override { return scenes_.start_in(scene, course_); }
    bool running() const override { return course_->running != 0; }
    void skip() override {
        constexpr int end = 10000;
        course_->clock = end;
    }
    void add_step() override { ++course_->clock; }

private:
    ScenePlayer& scenes_;
    std::shared_ptr<Course> course_ = std::make_shared<Course>();
};

void ScenePlayer::start(int scene, SceneThen then) {
    parts_.screens.start(std::make_unique<SceneRun>(parts_.tools, parts_.level_state(), std::make_shared<Host>(*this), scene,
                                                    [this, then] { parts_.screens.after_this([this, then] { go_on_with(then); }); }));
}

void ScenePlayer::start_opening() {
    parts_.screens.end_all();
    start(opening, SceneThen::title_from_white);
}

void ScenePlayer::go_on_with(SceneThen then) {
    switch (then) {
    case SceneThen::title_from_black: return parts_.ways.show_title(engine::Display::Shade::black);
    case SceneThen::title_from_white: return parts_.ways.show_title(engine::Display::Shade::white);
    case SceneThen::level: return parts_.level.begin_from_black();
    case SceneThen::opening: return start_opening();
    case SceneThen::nothing: return;
    }
}

void ScenePlayer::go_on_in(int scene) {
    parts_.screens.after_this([this, scene] {
        parts_.level_state().scene_skipped = 0;
        now_->clock = 0;
        start_story(scene, now_);
    });
}

void ScenePlayer::add(std::unique_ptr<Screen> screen, const std::shared_ptr<Course>& course) { parts_.screens.start(std::move(screen), {course, &course->running}); }

bool ScenePlayer::start_in(int scene, const std::shared_ptr<Course>& course) {
    if (scene == logos)
        add(std::make_unique<Logos>(parts_.assets, parts_.graphics.display(), parts_.sound), course);
    else if (scene == opening)
        add(std::make_unique<Opening>(parts_.tools), course);
    else if (scene == kamehameha || find_announcement(scene) != nullptr || story::find_script(scene) != nullptr)
        start_story(scene, course);
    else if (has_talk(scene))
        start_talk(scene, course);
    else
        return false;  // some numbers have no scene: such a one is over at once
    return true;
}

void ScenePlayer::start_story(int scene, const std::shared_ptr<Course>& course) {
    now_ = course;
    auto clock = std::make_unique<Clock>(parts_, course);
    const std::uint32_t tiles = course->free_tiles;
    if (scene == kamehameha) {
        add(std::make_unique<KamehamehaScene>(parts_.tools, std::move(clock), tiles), course);
        course->free_tiles += KamehamehaScene::unused_room + TextBox::mark_size;
    } else if (const Announcement* const announcement = find_announcement(scene); announcement != nullptr) {
        add(std::make_unique<AnnouncementScene>(parts_.tools, std::move(clock), *announcement, tiles), course);
        course->free_tiles += TextBox::mark_size;
    } else {
        const StoryScript& script = *story::find_script(scene);
        add(std::make_unique<StoryScene>(parts_.tools, std::move(clock), script, tiles), course);
        course->free_tiles += script.unused_room + script.room_for_figures + TextBox::mark_size;
    }
}

void ScenePlayer::start_talk(int scene, const std::shared_ptr<Course>& course) {
    const TalkScript& script = talk_script(scene);
    if (script.removes_status) parts_.status.remove();
    const std::uint32_t first_tiles = course->free_tiles;
    course->free_tiles += script.unused_room + Talk::tail_size;
    Player& player = parts_.player.player();
    const engine::TaskId task =
        parts_.screens.start(std::make_unique<Talk>(parts_.world, player, std::make_shared<Clock>(parts_, course), script, first_tiles), {course, &course->running});
    if (scene != only_bars) course->free_tiles += TextBox::mark_size;
    if (scene == cannot_be_skipped) return;
    parts_.screens.start(std::make_unique<TalkSkip>(parts_.world, player, scene, [this, task, course, number = parts_.screens.number_of(task)] {
        if (course->running == 0) return;
        --course->running;
        if (parts_.screens.number_of(task) == number) parts_.tasks.end(task);
    }));
}

}  // namespace game
