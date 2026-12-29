#pragma once
// The sound of the PSP.
#include "Engine/Interfaces/Audio.hpp"
#include "Backends/Audio/PSPMediaEngine/MediaEngine.hpp"

#include <array>
#include <atomic>
#include <cstdint>
#include <span>
#include <string>

namespace platforms::psp {

// A thread of its own gives blocks to the loudspeaker as soon as it has room. The Media Engine mixes them, always: the processor of the game never does. When the
// Media Engine stops it is started again; when that does not help the game is silent and the log says why.
class Loudspeaker final : public engine::Sound {
public:
    void open() override;
    int rate() const override { return 22050; }  // the recordings of the game are lower than that; 44100 takes twice the time
    void add(std::span<const std::int16_t> samples) override;
    bool mix(const engine::sound::MixRequest& request) override;
    int waiting() const override { return static_cast<int>(written_ - played_ + asked_pairs_ - fetched_pairs_); }

    // Sleep comes, or the end. Waits for nothing, the system calls it
    void fall_asleep();
    void wake_up();

private:
    static constexpr unsigned block = 512;
    static constexpr unsigned room = 16 * 1024;  // pairs

    bool reserve() const;
    enum class Reason { sleep, fault };
    void start_helper_again(Reason reason);
    void mend(const std::string& fault);
    static int run(unsigned size, void* self);
    void play();
    void fetch();
    bool is_expected() const;
    void forget_asked();
    bool stands_still(unsigned now);
    void give_up(const std::string& why);

    std::array<std::int16_t, 2 * room> samples_{};
    std::array<std::array<std::int16_t, 2 * block>, 2> blocks_{};
    std::atomic<unsigned> written_ = 0;
    std::atomic<unsigned> played_ = 0;

    // This thread is more important than the game's and never waits while it fetches. So the game never sees it at half its work, and needs no lock.
    MediaEngine engine_;
    std::atomic<bool> has_helper_ = false;
    std::atomic<unsigned> asked_pairs_ = 0;    // the game counts
    std::atomic<unsigned> fetched_pairs_ = 0;  // the thread counts
    unsigned last_done_ = 0;
    unsigned moved_at_ = 0;  // when the helper was seen to go on, in microseconds
    std::atomic<unsigned> parked_at_ = 0;  // 0: it is not
    std::atomic<int> parked_steps_ = 0;    // the game went on for so long meanwhile. The clock goes on in sleep, too
    bool runs_since_sleep_ = false;        // it was started again already

    int faults_ = 0;
};

}  // namespace platforms::psp
