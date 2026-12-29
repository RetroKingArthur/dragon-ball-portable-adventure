#include "Platform/PSP/Log/Log.hpp"

#include "Platform/PSP/System/Platform.hpp"

#include <pspctrl.h>
#include <pspdebug.h>
#include <pspiofilemgr.h>
#include <pspkernel.h>

#include <stdexcept>

namespace platforms::psp {
namespace {

class Locked {
public:
    explicit Locked(int lock) : lock_(lock) { sceKernelWaitSema(lock_, 1, nullptr); }
    ~Locked() { sceKernelSignalSema(lock_, 1); }
    Locked(const Locked&) = delete;
    Locked& operator=(const Locked&) = delete;

private:
    int lock_;
};

}  // namespace

Notes::Notes(const std::filesystem::path& folder)
    : file_((folder / "log.txt").string()), lock_(sceKernelCreateSema("notes", 0, 1, 1, nullptr)), writes_(sceKernelCreateSema("log", 0, 1, 1, nullptr)) {
    keep_older(folder);
    if (const int file = sceIoOpen(file_.c_str(), PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777); file >= 0) sceIoClose(file);
    constexpr int after_the_game = 0x30;
    thread_ = sceKernelCreateThread("log", run, after_the_game, 0x2000, PSP_THREAD_ATTR_USER, nullptr);
    Notes* self = this;
    if (thread_ >= 0) sceKernelStartThread(thread_, sizeof self, static_cast<void*>(&self));
}

void Notes::keep_older(const std::filesystem::path& folder) {
    const std::string last = (folder / "log.txt").string();
    const std::string one_before = (folder / "log-1.txt").string();
    const std::string two_before = (folder / "log-2.txt").string();
    SceIoStat about{};
    if (sceIoGetstat(last.c_str(), &about) < 0) return;
    sceIoRemove(two_before.c_str());
    sceIoRename(one_before.c_str(), two_before.c_str());
    sceIoRename(last.c_str(), one_before.c_str());
}

int Notes::run(unsigned, void* self) {
    for (auto* const notes = *static_cast<Notes**>(self);;) {
        sceKernelSleepThread();  // a call to wake up that comes earlier is not lost
        notes->write_rest();
    }
}

void Notes::note(std::string_view line) {
    {
        const Locked now(lock_);
        waiting_.append(line).append("\r\n");
    }
    sceKernelWakeupThread(thread_);
}

void Notes::write_rest() {
    const Locked writing(writes_);  // so that nothing gets before something older
    std::string text;
    {
        const Locked now(lock_);
        text.swap(waiting_);
    }
    if (text.empty()) return;
    if (const int file = sceIoOpen(file_.c_str(), PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND, 0777); file >= 0) {
        const int written = sceIoWrite(file, text.data(), text.size());
        sceIoClose(file);
        if (written > 0) text.erase(0, static_cast<std::size_t>(written));
    }
    if (text.empty()) return;
    // Right after sleep the memory stick is not there yet: it comes with the next line
    const Locked now(lock_);
    waiting_.insert(0, text);
}

void Notes::tell(std::string_view text) { tell_mistake(text); }

void Notes::tell_mistake(std::string_view text) {
    note(text);
    write_rest();
    pspDebugScreenInit();
    pspDebugScreenPrintf("Dragon Ball: Advanced Adventure\n\n");
    pspDebugScreenPrintData(text.data(), static_cast<int>(text.size()));
    pspDebugScreenPrintf("\n\nThis is also in log.txt beside the program.\nPress a button to go on.");
    SceCtrlData state{};
    constexpr unsigned any = PSP_CTRL_CROSS | PSP_CTRL_CIRCLE | PSP_CTRL_SQUARE | PSP_CTRL_TRIANGLE | PSP_CTRL_START;
    do sceCtrlReadBufferPositive(&state, 1);
    while (!leaving() && (state.Buttons & any) != 0);
    do sceCtrlReadBufferPositive(&state, 1);
    while (!leaving() && (state.Buttons & any) == 0);
}

}  // namespace platforms::psp
