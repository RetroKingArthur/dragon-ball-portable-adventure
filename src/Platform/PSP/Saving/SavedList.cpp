#include "Platform/PSP/Saving/SavedList.hpp"

#include "Backends/Renderer/PSPGU/GuScreen.hpp"
#include "Engine/Interfaces/Services.hpp"

#include <pspdisplay.h>
#include <pspkernel.h>
#include <psputility.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace platforms::psp {
namespace {

constexpr int nothing_there = static_cast<int>(0x80110307);
constexpr std::uint32_t too_long = 30 * 1000 * 1000;  // microseconds
constexpr std::size_t most_bytes = 2048;

// What the system gets lies in the image of the program: the lowest part of the memory, where every PSP has some. The heap goes beyond what the first ones had.
struct {
    alignas(64) SceUtilitySavedataParam asked;
    alignas(64) std::array<std::uint8_t, most_bytes> bytes;
    alignas(64) MenuPictures::Room icon;
    alignas(64) MenuPictures::Room background;
} low;

template <std::size_t size>
void copy_text(char (&to)[size], std::string_view text) {
    std::fill(std::begin(to), std::end(to), '\0');
    std::copy_n(text.begin(), std::min(text.size(), size - 1), to);
}

void give_picture(PspUtilitySavedataFileData& to, std::span<std::uint8_t> picture) {
    if (picture.empty()) return;
    to.buf = picture.data();
    to.bufSize = to.size = picture.size();
}

}  // namespace

SavedList::SavedList(GuScreen& display, std::string program) : display_(display), program_(std::move(program)), pictures_(low.icon, low.background) {}

void SavedList::note(const char* what) const {
    std::array<char, 200> text{};
    std::snprintf(text.data(), text.size(), "saved games, %s: %s, system says %08x and %08x, %u bytes, %u ms; memory for the system: %u KB, largest %u KB",
                  work_ == Work::write ? "writing" : "reading", what, static_cast<unsigned>(started_), static_cast<unsigned>(low.asked.base.result), static_cast<unsigned>(low.asked.dataSize),
                  static_cast<unsigned>((sceKernelGetSystemTimeLow() - begun_at_) / 1000), static_cast<unsigned>(sceKernelTotalFreeMemSize() / 1024), static_cast<unsigned>(sceKernelMaxFreeMemSize() / 1024));
    engine::services().messages->note(text.data());
}

void SavedList::start(Work work, std::span<const std::uint8_t> bytes, const engine::SaveLook* look) {
    SceUtilitySavedataParam& asked = low.asked;
    asked = {};
    low.bytes.fill(0);
    asked.base.size = sizeof asked;
    sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &asked.base.language);
    sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_UNKNOWN, &asked.base.buttonSwap);
    asked.base.graphicsThread = 0x11;
    asked.base.accessThread = 0x13;
    asked.base.fontThread = 0x12;
    asked.base.soundThread = 0x10;
    asked.mode = work == Work::write ? PSP_UTILITY_SAVEDATA_AUTOSAVE : PSP_UTILITY_SAVEDATA_AUTOLOAD;
    asked.overwrite = 1;
    // None of these three may ever change: the entries that players have need them
    copy_text(asked.gameName, "DBAA00001");
    copy_text(asked.saveName, "SAVES");  // `ALL` was an older form
    std::copy_n("DragonBallModern", sizeof asked.key, asked.key);  // the system wants one of sixteen letters; it hides nothing
    copy_text(asked.fileName, "SAVED.BIN");
    asked.dataBuf = low.bytes.data();
    asked.dataBufSize = low.bytes.size();
    if (work == Work::write) {
        std::ranges::copy(bytes, low.bytes.begin());
        asked.dataSize = bytes.size();
        copy_text(asked.sfoParam.title, look->title);
        copy_text(asked.sfoParam.savedataTitle, "Saved games");
        copy_text(asked.sfoParam.detail, look->text);
        asked.sfoParam.parentalLevel = 1;
        give_picture(asked.icon0FileData, pictures_.icon());
        give_picture(asked.pic1FileData, pictures_.background());
    }
    work_ = work;
    was_seen_ = is_closing_ = false;
    begun_at_ = sceKernelGetSystemTimeLow();
    sceKernelDcacheWritebackInvalidateAll();
    display_.wait_for_chip();
    started_ = sceUtilitySavedataInitStart(&asked);
}

// Only when the system has been seen at work and has nothing to do any more it is over: right after the start it can still say that nothing runs
SavedList::Step SavedList::step() {
    if (started_ < 0) {
        note("not begun");
        return Step::not_done;
    }
    const int status = sceUtilitySavedataGetStatus();
    if (status > PSP_UTILITY_DIALOG_NONE) was_seen_ = true;
    if (status == PSP_UTILITY_DIALOG_VISIBLE) {
        display_.wait_for_chip();
        sceUtilitySavedataUpdate(1);
    } else if (status == PSP_UTILITY_DIALOG_QUIT && !is_closing_) {
        display_.wait_for_chip();
        is_closing_ = sceUtilitySavedataShutdownStart() >= 0;
    } else if (status == PSP_UTILITY_DIALOG_NONE && was_seen_) {
        note(low.asked.base.result == 0 ? "ended" : "NOT DONE");
        return low.asked.base.result == 0 ? Step::ended : Step::not_done;
    }
    if (sceKernelGetSystemTimeLow() - begun_at_ < too_long) return Step::goes_on;
    note("NO END, given up");
    return Step::not_done;
}

std::vector<std::uint8_t> SavedList::load() {
    pictures_.read(program_);
    start(Work::read_again, {}, nullptr);
    Step now = Step::goes_on;
    while ((now = step()) == Step::goes_on) sceDisplayWaitVblankStart();
    work_ = Work::none;
    const int result = started_ < 0 ? started_ : low.asked.base.result;
    if (now == Step::not_done && result == nothing_there) return {};
    // Without any bytes too: a new game would be written over them
    if (now == Step::not_done || low.asked.dataSize == 0 || low.asked.dataSize > most_bytes) {
        std::array<char, 160> text{};
        std::snprintf(text.data(), text.size(), "The saved games in the PSP's list cannot be read (%08x).\nThey were left as they are. Delete them in the menu of the PSP to begin anew.",
                      static_cast<unsigned>(result));
        throw std::runtime_error(text.data());
    }
    return {low.bytes.begin(), low.bytes.begin() + static_cast<std::ptrdiff_t>(low.asked.dataSize)};
}

engine::SaveState SavedList::save(std::span<const std::uint8_t> bytes, const engine::SaveLook& look) {
    if (work_ == Work::none) {
        if (bytes.size() > most_bytes) return engine::SaveState::failed;
        given_.assign(bytes.begin(), bytes.end());
        start(Work::write, given_, &look);
    }
    const Step now = step();
    if (now == Step::goes_on) return engine::SaveState::goes_on;
    const Work done = std::exchange(work_, Work::none);
    if (now == Step::not_done) return engine::SaveState::failed;
    if (done == Work::write) {
        start(Work::read_again, {}, nullptr);
        return engine::SaveState::goes_on;
    }
    if (low.asked.dataSize != given_.size() || !std::equal(given_.begin(), given_.end(), low.bytes.begin())) {
        engine::services().messages->note("saved games: what was read again is NOT what was written");
        return engine::SaveState::failed;
    }
    // The game may have gone on in the meantime
    return std::ranges::equal(bytes, given_) ? engine::SaveState::done : engine::SaveState::goes_on;
}

}  // namespace platforms::psp
