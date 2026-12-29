#include "Platform/PSP/Files/FileSystem.hpp"

#include "Backends/Renderer/PSPGU/GuScreen.hpp"
#include "Platform/PSP/System/Platform.hpp"
#include "Engine/Interfaces/Services.hpp"
#include "Platform/Shared/Files/FileSystem.hpp"

#include <pspiofilemgr.h>
#include <pspkernel.h>

#include <stdexcept>

namespace platforms::psp {
namespace {

// After the PSP has slept, a file that was open is lost, and the memory stick needs a moment. It may also be taken out: then the game waits for it.
class StickFile final : public engine::File {
public:
    StickFile(std::string path, GuScreen& display) : path_(std::move(path)), display_(display), file_(sceIoOpen(path_.c_str(), PSP_O_RDONLY, 0)) {
        if (file_ < 0) fail();
        size_ = static_cast<std::size_t>(sceIoLseek32(file_, 0, PSP_SEEK_END));
    }
    ~StickFile() override {
        if (file_ >= 0) sceIoClose(file_);
    }
    StickFile(const StickFile&) = delete;
    StickFile& operator=(const StickFile&) = delete;

    std::size_t size() const override { return size_; }
    void read(std::size_t from, std::span<std::uint8_t> to) override {
        constexpr int patience = 10;
        for (int tries = 0; !try_to_read(from, to); ++tries) {
            if (leaving()) fail();
            if (tries == patience) {
                engine::services().messages->note("waiting for the memory stick");
                engine::services().system->keep_awake(false);  // that can take long
                display_.write_over("PLEASE PUT THE MEMORY STICK BACK");
            }
            if (file_ >= 0) sceIoClose(file_);
            sceKernelDelayThread(100 * 1000);
            file_ = sceIoOpen(path_.c_str(), PSP_O_RDONLY, 0);
        }
    }

private:
    bool try_to_read(std::size_t from, std::span<std::uint8_t> to) const {
        return file_ >= 0 && sceIoLseek32(file_, static_cast<int>(from), PSP_SEEK_SET) == static_cast<int>(from) &&
               sceIoRead(file_, to.data(), to.size()) == static_cast<int>(to.size());
    }
    [[noreturn]] void fail() const { throw std::runtime_error("cannot read " + path_); }

    std::string path_;
    GuScreen& display_;
    int file_;
    std::size_t size_ = 0;
};

}  // namespace

MemoryStick::MemoryStick(const char* program, GuScreen& display) : display_(display) {
    const std::string_view path(program);
    const std::size_t end = path.rfind('/');
    folder_ = end == std::string_view::npos ? std::string_view("ms0:/PSP/GAME/DragonBall") : path.substr(0, end);
}

bool MemoryStick::exists(const std::filesystem::path& path) const {
    SceIoStat about{};
    return sceIoGetstat(path.c_str(), &about) >= 0;
}

std::unique_ptr<engine::File> MemoryStick::open(const std::filesystem::path& path) const { return std::make_unique<StickFile>(path.string(), display_); }

bool MemoryStick::replace(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) const { return shared::PlainFiles().replace(path, bytes); }

}  // namespace platforms::psp
