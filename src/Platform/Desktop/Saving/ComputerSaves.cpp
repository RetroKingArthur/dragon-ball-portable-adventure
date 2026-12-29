#include "Platform/Desktop/Saving/ComputerSaves.hpp"

#include <fcntl.h>
#ifdef _WIN32
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#else
#include <sys/file.h>
#include <unistd.h>
#endif

#include <cerrno>

namespace platforms::desktop {
namespace {

#ifdef _WIN32

// Nobody else can open the file while it is open here
int open_alone(const std::filesystem::path& path, bool& is_in_use) {
    int file = -1;
    is_in_use = _wsopen_s(&file, path.c_str(), _O_RDWR | _O_CREAT | _O_BINARY | _O_NOINHERIT, _SH_DENYRW, _S_IREAD | _S_IWRITE) == EACCES;
    return file;
}

void close_file(int file) { _close(file); }

bool write_through(const std::filesystem::path& path) {
    if (std::filesystem::is_directory(path)) return true;  // Windows writes the names in a folder by itself
    int file = -1;
    if (_wsopen_s(&file, path.c_str(), _O_RDWR | _O_BINARY | _O_NOINHERIT, _SH_DENYNO, 0) != 0) return false;
    const bool good = _commit(file) == 0;
    _close(file);
    return good;
}

#else

int open_alone(const std::filesystem::path& path, bool& is_in_use) {
    const int file = open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    is_in_use = file >= 0 && flock(file, LOCK_EX | LOCK_NB) != 0 && errno == EWOULDBLOCK;
    if (!is_in_use) return file;
    close(file);
    return -1;
}

void close_file(int file) { close(file); }

bool write_through(const std::filesystem::path& path) {
    const int file = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (file < 0) return false;
    bool good = false;
#ifdef F_FULLFSYNC
    good = fcntl(file, F_FULLFSYNC) == 0;  // on a Mac fsync alone leaves it in the memory of the disk
#endif
    good = good || fsync(file) == 0;
    close(file);
    return good;
}

#endif

}  // namespace

ComputerSaves::~ComputerSaves() {
    if (lock_ >= 0) close_file(lock_);  // the system also does that when the program breaks off
}

std::vector<std::uint8_t> ComputerSaves::load() {
    if (lock_ < 0) {
        std::error_code error;
        std::filesystem::create_directories(folder(), error);
        bool is_in_use = false;
        lock_ = open_alone(folder() / "saved.lock", is_in_use);
        if (is_in_use) throw engine::SavesInUse("The game is already running, with the same saved games. Close it first.");
        // Without a lock, in a folder where nobody may write, nothing can be written over either
    }
    return SaveFolder::load();
}

bool ComputerSaves::bring_to_disk(const std::filesystem::path& path) const { return write_through(path); }

}  // namespace platforms::desktop
