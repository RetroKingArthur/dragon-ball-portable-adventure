#include "Backends/Audio/PSPMediaEngine/MediaEngine.hpp"

#include <pspiofilemgr.h>
#include <pspkernel.h>

#include <array>
#include <atomic>
#include <cstdio>
#include <iterator>

// By mcidclan, MIT licence. This header has the first code that the Media Engine runs, so only one file may include it.
#include <me-core.h>

namespace platforms::psp {
namespace {

using engine::sound::MixQueue;

constexpr std::uint32_t past_the_cache = 0x40000000;

// What both processors see. It is only used past the cache, and fills whole lines of it, so that nobody else's data brings an old copy back.
struct alignas(64) Board {
    std::atomic<std::uint32_t> is_up;
    std::atomic<std::uint32_t> shall_park;
    std::atomic<std::uint32_t> is_parked;
    std::uint32_t globals;  // two registers of the main processor: where the program's data lies, how it rounds
    std::uint32_t rounding;
    MixQueue queue;
};
Board board_memory;
MixQueue::Desk desk;  // only the one who works touches it

Board& board() { return *reinterpret_cast<Board*>(reinterpret_cast<std::uintptr_t>(&board_memory) | past_the_cache); }

}  // namespace
}  // namespace platforms::psp

// Where the Media Engine made a mistake: cause, place, address
extern "C" {
alignas(64) volatile std::uint32_t media_engine_fault[16];
}

// The library calls this at every interrupt and every mistake, with nothing but two registers to use. After a mistake it stays here for good: the main processor sees that no
// block comes any more, and in this loop it can also be put to sleep.
asm(R"(
    .text
    .globl meLibOnException
    .set push
    .set noreorder
    .set noat
meLibOnException:
    mfc0  $k1, $13
    andi  $k1, $k1, 0x7c
    bnez  $k1, 1f
    lui   $k0, %hi(media_engine_fault)
    jr    $ra
    nop
1:  addiu $k0, $k0, %lo(media_engine_fault)
    lui   $k1, 0x4000
    or    $k0, $k0, $k1
    mfc0  $k1, $14
    sw    $k1, 4($k0)
    mfc0  $k1, $8
    sw    $k1, 8($k0)
    mfc0  $k1, $13
    sw    $k1, 0($k0)
    sync
2:  b     2b
    nop
    .set pop
)");

namespace platforms::psp {
namespace {

volatile std::uint32_t* fault() { return reinterpret_cast<volatile std::uint32_t*>(reinterpret_cast<std::uintptr_t>(&media_engine_fault[0]) | past_the_cache); }

void allow_interrupts(bool on) {
    std::uint32_t status = 0;
    asm volatile("mfc0 %0, $12" : "=r"(status));
    status = on ? status | 1u : status & ~1u;
    asm volatile("mtc0 %0, $12\n sync" : : "r"(status));
}

// Stands still until its timer wakes it, once in a millisecond: that saves power, and nobody has to call it. Only here it can be interrupted. The library may then
// go on a command or two before the place where it was, so all of these can run twice.
[[gnu::noinline]] void wait_on_chip(const std::atomic<std::uint32_t>& asked, std::uint32_t done) {
    std::uint32_t before = 0;
    std::uint32_t with = 0;
    std::uint32_t now = 0;
    asm volatile(
        ".set push\n .set noreorder\n"
        "mfc0 %0, $12\n"
        "ori  %1, %0, 1\n"
        "mtc0 %1, $12\n"
        "sync\n"
        "lw   %2, 0(%3)\n"
        "bne  %2, %4, 1f\n"
        "nop\n"
        ".word 0x70000000\n"  // halt
        "nop\n"
        "1:\n"
        ".set pop\n"
        : "=&r"(before), "=&r"(with), "=&r"(now)
        : "r"(&asked), "r"(done)
        : "memory");
    allow_interrupts(false);
}

void serve(Board& shared) {
    shared.is_up.store(1);
    while (shared.shall_park.load() == 0)
        if (!shared.queue.work(desk)) wait_on_chip(shared.queue.news(), shared.queue.done());
}

bool is_emulator() {
    constexpr unsigned ask = 3;
    return sceIoDevctl("kemulator:", ask, nullptr, 0, nullptr, 0) >= 0;
}

int reset_in_kernel() {
    meLibReset();
    return 0;
}

}  // namespace

MixQueue& MediaEngine::queue() const { return board().queue; }

void MediaEngine::clear_board() {
    Board& shared = board();
    for (auto* const one : {&shared.is_up, &shared.shall_park, &shared.is_parked}) one->store(0);
    asm volatile("move %0, $gp" : "=r"(shared.globals));
    std::uint32_t rounding = 0;
    asm volatile("cfc1 %0, $31" : "=r"(rounding));
    constexpr std::uint32_t how = 0x01000003;  // no interrupts for mistakes in numbers, those need a system
    shared.rounding = rounding & how;
    shared.queue.clear();
}

bool MediaEngine::comes_up(int milliseconds) const {
    for (int i = 0; i < milliseconds; ++i) {
        if (board().is_up.load() != 0) return true;
        sceKernelDelayThread(1000);
    }
    return board().is_up.load() != 0;
}

bool MediaEngine::start() {
    // Also the recordings leave the cache of this processor here
    sceKernelDcacheWritebackInvalidateAll();
    clear_board();
    for (int i = 0; i < 16; ++i) fault()[i] = 0;
    if (is_emulator()) {
        error_ = "the emulator has none";
        return false;
    }
    if (const int result = meLibDefaultInit(); result < 0) {
        error_ = result == ERROR_ON_ME_IMG ? "this model is not known" : "the firmware does not let us, error " + std::to_string(result);
        return false;
    }
    if (comes_up(200) || restart()) return true;
    error_ = "it does not answer";
    return false;
}

bool MediaEngine::reset() { return kcall(reset_in_kernel, 0) >= 0 && comes_up(20); }

void MediaEngine::park() { board().shall_park.store(1); }

bool MediaEngine::is_parked() const { return board().is_parked.load() != 0; }

bool MediaEngine::restart() {
    // If it still runs it shall not be cut off in the middle of a block. After sleep it is gone and does not answer.
    park();
    for (int i = 0; i < 20 && !is_parked(); ++i) sceKernelDelayThread(1000);
    constexpr int tries = 5;  // now and then it does not answer at first
    for (int i = 0; i < tries; ++i) {
        if (i != 0) sceKernelDelayThread(100 * 1000);
        clear_board();
        if (reset()) return true;
    }
    error_ = "it does not come back";
    return false;
}

std::string MediaEngine::state() const {
    const Board& shared = board();
    std::array<char, 200> text{};
    std::snprintf(text.data(), text.size(), "asked %u, done %u, %s%s; mistake %08x at %08x, address %08x, code at %08x", static_cast<unsigned>(shared.queue.asked()),
                  static_cast<unsigned>(shared.queue.done()), shared.is_up.load() != 0 ? "is up" : "never came up", shared.is_parked.load() != 0 ? ", parked" : "", static_cast<unsigned>(fault()[0]),
                  static_cast<unsigned>(fault()[1]), static_cast<unsigned>(fault()[2]), static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(&meLibOnProcess)));
    return text.data();
}

}  // namespace platforms::psp

// The library calls these. First: before sleep, in the kernel of the main processor. It holds the Media Engine in reset, where it stays until restart().
extern "C" [[gnu::noinline]] void meLibOnSleep() {
    HW_SYS_RESET_ENABLE = 0x14;
    meLibSync();
}

// The whole life of the Media Engine
void meLibOnProcess() {
    meLibDcacheWritebackInvalidateAll();
    auto& shared = platforms::psp::board();
    asm volatile("move $gp, %0" : : "r"(shared.globals));
    asm volatile("ctc1 %0, $31" : : "r"(shared.rounding));
    constexpr unsigned char with_timer = 1;
    meLibExceptionHandlerInit(with_timer);
    platforms::psp::allow_interrupts(false);
    platforms::psp::serve(shared);
    // Sleep may take the power away at any moment now
    meLibDcacheWritebackInvalidateAll();
    shared.is_parked.store(1);
    meLibSync();
    for (;;) meLibDelayPipeline();
}
