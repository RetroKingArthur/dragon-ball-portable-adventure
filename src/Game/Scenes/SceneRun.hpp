#pragma once
// Plays a scene of the story by its number: waits until it is over, or the player has had enough of it, and goes on with what comes then.
#include "Game/Levels/LevelState.hpp"
#include "Game/Screens/Stage.hpp"

#include <functional>
#include <memory>

namespace game {

// The scene itself, and its time
class SceneHost {
public:
    virtual ~SceneHost() = default;
    // False if there is none with this number
    virtual bool start(int scene) = 0;
    virtual bool running() const = 0;
    // Also those that have a part in it stop waiting
    virtual void skip() = 0;
    virtual void add_step() = 0;
};

class SceneRun final : public Screen {
public:
    SceneRun(const ScreenTools& tools, LevelState& level, std::shared_ptr<SceneHost> host, int scene, std::function<void()> then)
        : tools_(tools), level_(level), host_(std::move(host)), scene_(scene), then_(std::move(then)) {}

    void begin() override;
    bool step(const Input& input) override;

private:
    enum class State { start, wait, end };

    void skip();

    const ScreenTools& tools_;
    LevelState& level_;
    std::shared_ptr<SceneHost> host_;
    int scene_;
    std::function<void()> then_;
    State state_ = State::start;
};

}  // namespace game
