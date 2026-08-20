#pragma once
#include <cstdint>
#include <vector>
#include <fstream>
#include <stdexcept>

// MSB-first bit writer.
class BitWriter
{
public:
    void write_bit(bool b);                          // one bit
    void write_bits(uint64_t value, int n);          // top n bits of value
    void write_bytes(const uint8_t *data, size_t n); // raw bytes, MSB-first
    void flush_partial(std::ostream &out);           // write complete bytes, keep partial byte (bounded-memory block flush)
    void flush(std::ostream &out);                   // final: complete bytes + zero-padded partial byte
    size_t bits_written() const;

private:
    std::vector<uint8_t> buffer_; // complete bytes, in write order
    uint8_t current_ = 0;         // in-progress byte
    int bit_count_ = 0;           // 0..7 bits in current_
};

// MSB-first streaming bit reader over a binary istream.
// Reads small chunks from the stream; at most `total_bits` bits are valid
// (bits beyond that are padding and must never be read).
class BitReader
{
public:
    explicit BitReader(std::istream &in, size_t total_bits);
    bool read_bit();
    uint64_t read_bits(int n);
    void read_bytes(uint8_t *out, size_t n); // n bytes = n*8 bits
    size_t bits_left() const;

private:
    std::istream &in_;
    size_t total_bits_;
    size_t pos_ = 0; // bits consumed
    std::vector<uint8_t> chunk_;
    size_t chunk_start_ = 0; // bit position of chunk_[0] in the stream
    void ensure_loaded(size_t bits_needed);
};

// little-endian helpers
void write_le(std::ostream &out, uint32_t v);
void write_le(std::ostream &out, uint64_t v);
void read_le(std::istream &in, uint32_t &v);
void read_le(std::istream &in, uint64_t &v);
