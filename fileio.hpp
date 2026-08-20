#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <fstream>
#include <stdexcept>

// Streaming reader: opens a file, reports its size, reads it in chunks.
// Never holds more than one chunk in RAM.
class FileReader {
public:
    explicit FileReader(const std::string &path);  // throws runtime_error if unopenable
    uint64_t size() const;                          // file size in bytes
    // Reads up to `max_bytes` starting at offset `pos`.
    // Returns number of bytes actually read (0 at EOF).
    size_t read(uint8_t *buf, size_t max_bytes, uint64_t pos);
    void close();
private:
    std::ifstream in_;
    uint64_t size_ = 0;
};

// Pass-1 helper: stream `path` and add every byte to `freq[256]`.
void accumulate_frequencies(const std::string &path, uint64_t freq[256]);
