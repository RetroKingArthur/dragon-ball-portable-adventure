#pragma once
// The second processor of the PSP. It mixes what lies in the queue and does nothing else.
#include "Engine/Audio/Mixing/MixQueue.hpp"

#include <cstdint>
#include <string>

namespace platforms::psp {

class MediaEngine {
public:
    // False: it does not run, error() says why. Everything it shall read has to be in the memory by now.
    bool start();
    const std::string& error() const { return error_; }

    engine::sound::MixQueue& queue() const;

    // Before sleep: it finishes the block it is at, touches no memory any more and waits for being reset. Comes back at once, may be called from anywhere.
    void park();
    bool is_parked() const;
    // After sleep its memory is lost. The queue is empty afterwards. May take half a second when it does not want to, at best 2 ms.
    bool restart();

    std::string state() const;  // for the log, when something is wrong

private:
    bool reset();
    bool comes_up(int milliseconds) const;
    static void clear_board();

    std::string error_;
};

}  // namespace platforms::psp
