// Reads WAV files (16 bit) for atracdenc, in place of its reader that needs libsndfile
#include "wav.h"
#include "utf8_file.h"
#include "file.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {

class WavFile final : public IPCMProviderImpl {
public:
    explicit WavFile(const std::string& path) {
        const TFilePtr file(NAtracDEnc::FOpenUtf8(path, "rb"));
        if (!file) throw std::runtime_error("unable to open input file '" + path + "'");
        std::uint8_t part[8];
        std::uint8_t head[12];
        if (std::fread(head, 1, 12, file.get()) != 12 || std::memcmp(head, "RIFF", 4) != 0 || std::memcmp(head + 8, "WAVE", 4) != 0) throw std::runtime_error("not a WAV file");
        while (std::fread(part, 1, 8, file.get()) == 8) {
            const std::uint32_t size = part[4] | part[5] << 8 | part[6] << 16 | std::uint32_t(part[7]) << 24;
            std::vector<std::uint8_t> bytes(size + (size & 1));
            bytes.resize(std::fread(bytes.data(), 1, bytes.size(), file.get()));
            if (std::memcmp(part, "fmt ", 4) == 0 && bytes.size() >= 16) {
                channels_ = bytes[2];
                rate_ = bytes[4] | bytes[5] << 8 | bytes[6] << 16;
                if (bytes[0] != 1 || bytes[14] != 16) channels_ = 0;
            } else if (std::memcmp(part, "data", 4) == 0) {
                samples_ = std::move(bytes);
            }
        }
        if (channels_ == 0 || samples_.empty()) throw std::runtime_error("only WAV files with 16 bits");
    }
    size_t GetChannelsNum() const override { return channels_; }
    size_t GetSampleRate() const override { return rate_; }
    size_t GetTotalSamples() const override { return samples_.size() / (2 * channels_); }
    size_t Read(TPCMBuffer& to, size_t count) override {
        const size_t given = std::min(count, GetTotalSamples() - at_);
        for (size_t i = 0; i < given; ++i, ++at_)
            for (size_t c = 0; c < channels_; ++c) {
                const size_t place = 2 * (at_ * channels_ + c);
                to[i][c] = static_cast<float>(static_cast<std::int16_t>(samples_[place] | samples_[place + 1] << 8)) / 32768.0f;
            }
        return given;
    }
    size_t Write(const TPCMBuffer&, size_t) override { return 0; }

private:
    size_t channels_ = 0, rate_ = 0, at_ = 0;
    std::vector<std::uint8_t> samples_;
};

}  // namespace

IPCMProviderImpl* CreatePCMIOReadImpl(const std::string& path) { return new WavFile(path); }
IPCMProviderImpl* CreatePCMIOWriteImpl(const std::string&, int, int) { throw std::runtime_error("this one only writes ATRAC"); }
