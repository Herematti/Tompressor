# Step 1: bitstream — BitWriter / BitReader / LE helpers

Create `bitstream.hpp` and `bitstream.cpp`. No dependencies on other steps.

## bitstream.hpp

```cpp
#pragma once
#include <cstdint>
#include <vector>
#include <fstream>
#include <stdexcept>

// MSB-first bit writer.
class BitWriter {
public:
    void write_bit(bool b);                          // one bit
    void write_bits(uint64_t value, int n);           // top n bits of value
    void write_bytes(const uint8_t *data, size_t n);  // raw bytes, MSB-first
    void flush_partial(std::ostream &out);            // write complete bytes, keep partial byte (bounded-memory block flush)
    void flush(std::ostream &out);                    // final: complete bytes + zero-padded partial byte
    size_t bits_written() const;

private:
    std::vector<uint8_t> buffer_;   // complete bytes, in write order
    uint8_t current_ = 0;           // in-progress byte
    int bit_count_ = 0;             // 0..7 bits in current_
};

// MSB-first streaming bit reader over a binary istream.
// Reads small chunks from the stream; at most `total_bits` bits are valid
// (bits beyond that are padding and must never be read).
class BitReader {
public:
    explicit BitReader(std::istream &in, size_t total_bits);
    bool read_bit();
    uint64_t read_bits(int n);
    void read_bytes(uint8_t *out, size_t n);   // n bytes = n*8 bits
    size_t bits_left() const;
private:
    std::istream &in_;
    size_t total_bits_;
    size_t pos_ = 0;            // bits consumed
    std::vector<uint8_t> chunk_;
    size_t chunk_start_ = 0;    // bit position of chunk_[0] in the stream
    void ensure_loaded(size_t bits_needed);
};

// little-endian helpers
void write_le(std::ostream &out, uint32_t v);
void write_le(std::ostream &out, uint64_t v);
void read_le(std::istream &in, uint32_t &v);
void read_le(std::istream &in, uint64_t &v);
```

## bitstream.cpp — required behavior

`BitWriter`:
- `write_bit(b)`: `current_ |= b << (7 - bit_count_)`; `bit_count_++`; when
  `bit_count_ == 8` push `current_` into `buffer_`, reset to 0/0.
- `write_bits(value, n)`: for i from n-1 down to 0: `write_bit((value >> i) & 1)`.
- `write_bytes`: per byte, 8 bits MSB-first.
- `flush_partial(out)`: write all bytes in `buffer_` to `out`, clear
  `buffer_`; keep `current_`/`bit_count_` (the partial byte).
- `flush(out)`: `flush_partial(out)`, then if `bit_count_ > 0` write
  `current_` (remaining low bits are already zero — that is the padding).
  Throw if the stream write fails.
- `bits_written()`: `buffer_.size() * 8 + bit_count_`.

`BitReader` (streaming, bounded memory):
- Ctor: `in_` must be positioned at the start of the payload. `total_bits_`
  given by caller. `chunk_` sized e.g. 1 MiB; `ensure_loaded` refills via
  `in_.read(chunk_.data() + offset, len)` in ≤ 64 KiB sub-reads until
  `bits_needed` bits are available, or throws `runtime_error("unexpected end of bitstream")`.
- `read_bit()`: load 1 bit; return
  `(chunk_[(pos_ - chunk_start_) >> 3] >> (7 - ((pos_ - chunk_start_) & 7))) & 1`;
  `pos_++`.
- `read_bits(n)`: accumulate n `read_bit()` results MSB-first into a `uint64_t`.
- `read_bytes(out, n)`: n*8 bits → n bytes.
- `bits_left()`: `total_bits_ - pos_`.
- Throw `runtime_error` on any read past `total_bits_`.

LE helpers: 4/8 bytes, least significant first, via `in.read`/`out.write`.

## Verification (standalone)

Throwaway `test_bitstream.cpp` (delete afterwards):
1. BitWriter: write 13 bits `10110001 01010`, flush to a temp file →
   exactly 2 bytes, second byte's low 3 bits are 0.
2. BitReader: wrap the temp file with `total_bits = 13`, read the 13 bits back,
   assert they equal what was written; `bits_left() == 0`.
Then delete the test file.
