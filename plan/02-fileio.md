# Step 2: fileio — chunked FileReader + streaming frequency scan

Create `fileio.hpp` and `fileio.cpp`. No dependencies on other steps.

## fileio.hpp

```cpp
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
```

## fileio.cpp — required behavior

`FileReader`:
- Ctor: open `std::ifstream(path, ios::binary)`. Throw
  `runtime_error("failed to open file " + path)` if not open.
  Get size via `tellg` with `ios::ate` (same trick as old `open_file.cpp`).
- `read(buf, max, pos)`: `in_.seekg(pos)`; if seek fails (pos >= size) return 0.
  `in_.read(reinterpret_cast<char*>(buf), max)`; return `in_.gcount()`.
- `close()`: close the stream.

`accumulate_frequencies(path, freq)`:
- Open the file binary; read in 64 KiB chunks with `file.read`; for each byte
  read do `freq[byte]++`. Loop until `gcount() == 0`.
- Throw `runtime_error` on open/read failure.
- Must handle 0-byte files (no-op).

## Verification (standalone)

Throwaway test: create a 1 MB file of known content, run
`accumulate_frequencies`, assert `freq` matches a manual count of the same
file. Delete the test file afterwards.
