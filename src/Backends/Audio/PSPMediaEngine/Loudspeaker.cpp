#include "Backends/Audio/PSPMediaEngine/Loudspeaker.hpp"

#include "Engine/Interfaces/Services.hpp"

#include <pspaudio.h>
#include <pspkernel.h>

#include <algorithm>
#include <array>
#include <string>

namespace platforms::psp {

bool Loudspeaker::reserve() const {
    constexpr int both_sides = 2;
    return sceAudioSRCChReserve(block, rate(), both_sides) >= 0;
}

void Loudspeaker::open() {
    if (!reserve()) {
        engine::services().messages->note("no sound: no free channel");
        return;
    }
    if (engine_.start()) {
        moved_at_ = sceKernelGetSystemTimeLow();
        has_helper_ = true;
        engine::services().messages->note("sound: mixed by the Media Engine");
    } else {
        engine::services().messages->note("no sound, the Media Engine does not run: " + engine_.error());
    }
    const int thread = sceKernelCreateThread("sound", run, 0x12, 0x1000, PSP_THREAD_ATTR_USER, nullptr);
    Loudspeaker* self = this;
    if (thread < 0 || sceKernelStartThread(thread, sizeof self, static_cast<void*>(&self)) < 0) engine::services().messages->note("no sound: no thread");
}

int Loudspeaker::run(unsigned, void* self) {
    (*static_cast<Loudspeaker**>(self))->play();
    return 0;
}

void Loudspeaker::play() {
    for (std::size_t which = 0;; which ^= 1) {
        auto& out = blocks_[which];  // the other one is still being heard
        fetch();
        // The block before is still being heard for 23 ms: time enough for what is nearly finished
        constexpr int patience = 10;
        for (int i = 0; i < patience && written_ - played_ < block && is_expected(); ++i) {
            sceKernelDelayThread(1000);
            fetch();
        }
        const unsigned from = played_.load(std::memory_order_acquire);
        if (written_.load(std::memory_order_acquire) - from >= block) {
            for (std::size_t i = 0; i < 2 * block; ++i) out[i] = samples_[(2 * from + i) % samples_.size()];
            played_.store(from + block, std::memory_order_release);
        } else {
            out.fill(0);
        }
        if (sceAudioSRCOutputBlocking(PSP_AUDIO_VOLUME_MAX, out.data()) >= 0) continue;
        // The channel was lost, perhaps in sleep. Without a pause this thread would leave no time to the game
        sceKernelDelayThread(100 * 1000);
        sceAudioSRCChRelease();
        reserve();
    }
}

void Loudspeaker::add(std::span<const std::int16_t> samples) {
    const unsigned to = written_.load(std::memory_order_relaxed);
    const std::size_t count = 2 * std::min<std::size_t>(samples.size() / 2, room - (to - played_.load(std::memory_order_acquire)));
    const std::size_t place = 2 * to % samples_.size();
    const std::size_t before_end = std::min(count, samples_.size() - place);
    std::copy_n(samples.begin(), before_end, samples_.begin() + place);
    std::copy_n(samples.begin() + static_cast<std::ptrdiff_t>(before_end), count - before_end, samples_.begin());
    written_.store(to + static_cast<unsigned>(count / 2), std::memory_order_release);
}

// The helper has been asked for enough, but has not finished it
bool Loudspeaker::is_expected() const { return has_helper_ && parked_at_ == 0 && waiting() >= static_cast<int>(block); }

// What the helper has finished goes to the samples that wait
void Loudspeaker::fetch() {
    if (!has_helper_) return;
    engine::sound::MixQueue& queue = engine_.queue();
    for (auto next = queue.next(); !next.empty() && room - (written_ - played_) >= next.size() / 2; next = queue.next()) {
        add(next);
        fetched_pairs_ += static_cast<unsigned>(next.size() / 2);
        queue.fetched();
    }
}

bool Loudspeaker::mix(const engine::sound::MixRequest& request) {
    if (!has_helper_) return true;  // silence
    const unsigned now = sceKernelGetSystemTimeLow();
    if (parked_at_ != 0) {
        constexpr int long_ago = 180;
        if (++parked_steps_ > long_ago) start_helper_again(Reason::sleep);  // no sleep has come after all
        return true;  // and until then nobody hears anything
    }
    engine::sound::MixQueue& queue = engine_.queue();
    if (stands_still(now)) {
        mend("it stood still");
        return true;
    }
    if (!queue.ask(request)) {
        mend("there was no room for more");
        return true;
    }
    asked_pairs_ += request.pairs;
    return true;
}

bool Loudspeaker::stands_still(unsigned now) {
    constexpr unsigned patience = 200'000;
    const unsigned done = engine_.queue().done();
    if (done != last_done_ || done == engine_.queue().asked()) {
        last_done_ = done;
        moved_at_ = now;
    }
    return now - moved_at_ > patience;
}

void Loudspeaker::forget_asked() {
    fetched_pairs_ = asked_pairs_.load();
    last_done_ = 0;
    moved_at_ = sceKernelGetSystemTimeLow();
}

// The game goes on in silence
void Loudspeaker::give_up(const std::string& why) {
    has_helper_ = false;
    forget_asked();
    engine::services().messages->note("no sound from now on, " + why + " (" + engine_.state() + ")");
}

void Loudspeaker::fall_asleep() {
    if (!has_helper_) return;
    parked_steps_ = 0;
    runs_since_sleep_ = false;
    parked_at_ = sceKernelGetSystemTimeLow() | 1u;
    engine_.park();
}

void Loudspeaker::wake_up() {
    if (has_helper_ && !runs_since_sleep_) start_helper_again(Reason::sleep);
}

// What was asked for is lost: a short silence. Each time holds up the game for up to half a second, so not without end
void Loudspeaker::mend(const std::string& fault) {
    constexpr int most = 5;
    if (++faults_ > most) {
        give_up(fault + ", too often");
        return;
    }
    engine::services().messages->note("sound: the Media Engine is started again, " + fault + " (" + engine_.state() + ")");
    start_helper_again(Reason::fault);
}

void Loudspeaker::start_helper_again(Reason reason) {
    runs_since_sleep_ = true;
    const bool was_parked = engine_.is_parked();
    has_helper_ = false;  // the thread shall not look into the queue meanwhile
    const bool runs = engine_.restart();
    forget_asked();
    parked_at_ = 0;
    if (!runs) {
        give_up(engine_.error());
        return;
    }
    has_helper_ = true;
    if (reason == Reason::sleep) engine::services().messages->note(was_parked ? "sound: the Media Engine was stopped and runs again" : "sound: the Media Engine runs again, but had not stopped before sleep");
}

}  // namespace platforms::psp
