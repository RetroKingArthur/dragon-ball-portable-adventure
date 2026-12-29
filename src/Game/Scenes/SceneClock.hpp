#pragma once
// The time of a scene, in steps. It goes on by itself; the scene holds it while somebody reads.
namespace game {

class SceneClock {
public:
    virtual ~SceneClock() = default;
    virtual int time() const = 0;
    virtual void set_time(int time) = 0;
    // With Start. It stays so until the scene has ended.
    virtual bool skipped() const = 0;
};

}  // namespace game
