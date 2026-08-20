#include "fileio.hpp"

namespace
{
constexpr size_t kChunkSize = 64u << 10;  // 64 KiB
}

FileReader::FileReader(const std::string &path)
{
    in_.open(path, std::ios::binary | std::ios::ate);
    if (!in_.is_open())
        throw std::runtime_error("failed to open file " + path);
    size_ = static_cast<uint64_t>(in_.tellg());
    in_.seekg(0, std::ios::beg);
}

uint64_t FileReader::size() const
{
    return size_;
}

size_t FileReader::read(uint8_t *buf, size_t max_bytes, uint64_t pos)
{
    if (pos >= size_)
        return 0;
    in_.seekg(static_cast<std::streamoff>(pos), std::ios::beg);
    if (!in_)
        return 0;
    in_.read(reinterpret_cast<char *>(buf), static_cast<std::streamsize>(max_bytes));
    return static_cast<size_t>(in_.gcount());
}

void FileReader::close()
{
    in_.close();
}

void accumulate_frequencies(const std::string &path, uint64_t freq[256])
{
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open())
        throw std::runtime_error("failed to open file " + path);

    std::vector<uint8_t> chunk(kChunkSize);
    while (true)
    {
        in.read(reinterpret_cast<char *>(chunk.data()),
                static_cast<std::streamsize>(chunk.size()));
        size_t got = static_cast<size_t>(in.gcount());
        if (got == 0)
            break;
        if (got < chunk.size() && in.bad())
            throw std::runtime_error("failed to read file " + path);
        for (size_t i = 0; i < got; i++)
            freq[chunk[i]]++;
    }
}
