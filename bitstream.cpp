#include "bitstream.hpp"
#include <cstring>

// ---------------------------------------------------------------- BitWriter

void BitWriter::write_bit(bool b)
{
    current_ |= static_cast<uint8_t>(b << (7 - bit_count_));
    bit_count_++;
    if (bit_count_ == 8)
    {
        buffer_.push_back(current_);
        current_ = 0;
        bit_count_ = 0;
    }
}

void BitWriter::write_bits(uint64_t value, int n)
{
    for (int i = n - 1; i >= 0; i--)
        write_bit((value >> i) & 1);
}

void BitWriter::write_bytes(const uint8_t *data, size_t n)
{
    for (size_t i = 0; i < n; i++)
        for (int b = 7; b >= 0; b--)
            write_bit((data[i] >> b) & 1);
}

void BitWriter::flush_partial(std::ostream &out)
{
    if (!buffer_.empty())
    {
        out.write(reinterpret_cast<const char *>(buffer_.data()),
                  static_cast<std::streamsize>(buffer_.size()));
        buffer_.clear();
    }
    if (!out)
        throw std::runtime_error("failed to write bitstream");
}

void BitWriter::flush(std::ostream &out)
{
    flush_partial(out);
    if (bit_count_ > 0)
    {
        out.write(reinterpret_cast<const char *>(&current_), 1);
        if (!out)
            throw std::runtime_error("failed to write bitstream");
    }
    current_ = 0;
    bit_count_ = 0;
}

size_t BitWriter::bits_written() const
{
    return buffer_.size() * 8 + bit_count_;
}

// ---------------------------------------------------------------- BitReader

namespace
{
constexpr size_t kChunkSize = 1u << 20;  // 1 MiB sliding window
constexpr size_t kSubRead = 64u << 10;   // max 64 KiB per sub-read
constexpr size_t kSlideAfter = 256u << 10;
}

BitReader::BitReader(std::istream &in, size_t total_bits)
    : in_(in), total_bits_(total_bits)
{
    chunk_.reserve(kChunkSize);
}

void BitReader::ensure_loaded(size_t bits_needed)
{
    size_t need_end = pos_ + bits_needed;
    size_t window_end = chunk_start_ + chunk_.size() * 8;

    // slide the window once a meaningful amount of it is consumed
    size_t drop_bytes = (pos_ - chunk_start_) >> 3;
    if (drop_bytes >= kSlideAfter || (need_end > window_end && chunk_.size() > 2 * kChunkSize))
    {
        std::memmove(chunk_.data(), chunk_.data() + drop_bytes, chunk_.size() - drop_bytes);
        chunk_.resize(chunk_.size() - drop_bytes);
        chunk_start_ += drop_bytes * 8;
        window_end = chunk_start_ + chunk_.size() * 8;
    }

    if (need_end > window_end)
    {
        size_t need_bytes = (need_end - window_end + 7) >> 3;
        size_t old_size = chunk_.size();
        chunk_.resize(old_size + need_bytes);
        size_t to_read = need_bytes;
        while (to_read > 0)
        {
            size_t k = to_read < kSubRead ? to_read : kSubRead;
            in_.read(reinterpret_cast<char *>(chunk_.data() + old_size),
                     static_cast<std::streamsize>(k));
            size_t got = static_cast<size_t>(in_.gcount());
            if (got < k)
                throw std::runtime_error("unexpected end of bitstream");
            old_size += got;
            to_read -= got;
        }
    }
}

bool BitReader::read_bit()
{
    if (pos_ + 1 > total_bits_)
        throw std::runtime_error("read past end of bitstream");
    ensure_loaded(1);
    size_t off = pos_ - chunk_start_;
    bool b = (chunk_[off >> 3] >> (7 - (off & 7))) & 1;
    pos_++;
    return b;
}

uint64_t BitReader::read_bits(int n)
{
    if (pos_ + n > total_bits_)
        throw std::runtime_error("read past end of bitstream");
    uint64_t v = 0;
    for (int i = 0; i < n; i++)
        v = (v << 1) | static_cast<uint64_t>(read_bit());
    return v;
}

void BitReader::read_bytes(uint8_t *out, size_t n)
{
    if (n == 0)
        return;
    if (pos_ + n * 8 > total_bits_)
        throw std::runtime_error("read past end of bitstream");
    ensure_loaded(n * 8);  // whole range is covered from here on

    while (n > 0)
    {
        size_t off = pos_ - chunk_start_;
        size_t src = off >> 3;
        size_t shift = off & 7;

        if (shift == 0)
        {
            size_t k = n < (chunk_.size() - src) ? n : (chunk_.size() - src);
            if (k > 0)
            {
                std::memcpy(out, chunk_.data() + src, k);
                out += k;
                n -= k;
                pos_ += k * 8;
            }
        }
        else
        {
            uint8_t b = 0;
            for (int i = 0; i < 8; i++)
            {
                size_t bitpos = src * 8 + shift + i;
                b = (b << 1) | ((chunk_[bitpos >> 3] >> (7 - (bitpos & 7))) & 1);
            }
            *out++ = b;
            n--;
            pos_ += 8;
        }
    }
}

size_t BitReader::bits_left() const
{
    return total_bits_ - pos_;
}

// ---------------------------------------------------------------- LE helpers

void write_le(std::ostream &out, uint32_t v)
{
    uint8_t b[4] = {
        static_cast<uint8_t>(v & 0xff),
        static_cast<uint8_t>((v >> 8) & 0xff),
        static_cast<uint8_t>((v >> 16) & 0xff),
        static_cast<uint8_t>((v >> 24) & 0xff)
    };
    out.write(reinterpret_cast<const char *>(b), 4);
}

void write_le(std::ostream &out, uint64_t v)
{
    uint8_t b[8];
    for (int i = 0; i < 8; i++)
        b[i] = static_cast<uint8_t>((v >> (8 * i)) & 0xff);
    out.write(reinterpret_cast<const char *>(b), 8);
}

void read_le(std::istream &in, uint32_t &v)
{
    uint8_t b[4];
    in.read(reinterpret_cast<char *>(b), 4);
    if (!in)
        throw std::runtime_error("unexpected end of archive");
    v = static_cast<uint32_t>(b[0]) |
        (static_cast<uint32_t>(b[1]) << 8) |
        (static_cast<uint32_t>(b[2]) << 16) |
        (static_cast<uint32_t>(b[3]) << 24);
}

void read_le(std::istream &in, uint64_t &v)
{
    uint8_t b[8];
    in.read(reinterpret_cast<char *>(b), 8);
    if (!in)
        throw std::runtime_error("unexpected end of archive");
    v = 0;
    for (int i = 0; i < 8; i++)
        v |= static_cast<uint64_t>(b[i]) << (8 * i);
}
