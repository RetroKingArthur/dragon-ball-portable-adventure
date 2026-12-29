#include "Platform/Shared/Files/FileSystem.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace platforms::shared {
namespace {

class PlainFile final : public engine::File {
public:
    explicit PlainFile(const std::filesystem::path& path) : path_(path), stream_(path, std::ios::binary | std::ios::ate) {
        if (!stream_) fail();
        size_ = static_cast<std::size_t>(stream_.tellg());
    }
    std::size_t size() const override { return size_; }
    void read(std::size_t from, std::span<std::uint8_t> to) override {
        stream_.seekg(static_cast<std::streamoff>(from));
        stream_.read(reinterpret_cast<char*>(to.data()), static_cast<std::streamsize>(to.size()));
        if (!stream_) fail();
    }

private:
    [[noreturn]] void fail() const { throw std::runtime_error("cannot read " + path_.string()); }

    std::filesystem::path path_;
    std::ifstream stream_;
    std::size_t size_ = 0;
};

bool write(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) {
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    file.close();
    return !file.fail();
}

// A full or loose memory card is not always noticed while writing
bool is_the_same(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) {
    try {
        return std::ranges::equal(read_whole(path), bytes);
    } catch (const std::runtime_error&) {
        return false;
    }
}

}  // namespace

std::vector<std::uint8_t> read_whole(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file), {}};
    if (!file.is_open() || file.bad()) throw std::runtime_error("cannot read " + path.string());
    return bytes;
}

std::filesystem::path beside(const std::filesystem::path& path) { return path.string() + ".new"; }

bool write_beside(const std::filesystem::path& path, std::span<const std::uint8_t> bytes, const ToDisk& to_disk) {
    const std::filesystem::path unfinished = beside(path);
    if (write(unfinished, bytes) && (!to_disk || to_disk(unfinished)) && is_the_same(unfinished, bytes)) return true;
    std::error_code error;
    std::filesystem::remove(unfinished, error);
    return false;
}

bool put_in_place(const std::filesystem::path& from, const std::filesystem::path& to) {
    std::error_code error;
    std::filesystem::rename(from, to, error);
    if (!error) return true;
    // Not every machine puts a file in the place of another (the PSP does not). The new one is complete, so the old one may go first
    if (!std::filesystem::exists(from, error)) return false;
    std::filesystem::remove(to, error);
    std::filesystem::rename(from, to, error);
    return !error;
}

bool PlainFiles::replace(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) const {
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    return write_beside(path, bytes) && put_in_place(beside(path), path);
}

bool PlainFiles::exists(const std::filesystem::path& path) const {
    std::error_code error;
    return std::filesystem::exists(path, error);
}

std::unique_ptr<engine::File> PlainFiles::open(const std::filesystem::path& path) const { return std::make_unique<PlainFile>(path); }

}  // namespace platforms::shared
