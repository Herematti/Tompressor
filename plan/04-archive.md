# Step 4: archive — header (de)serialization

Create `archive.hpp` and `archive.cpp`. Depends on step 1 (LE helpers) only.

## archive.hpp

```cpp
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <fstream>

struct FileEntry {
    uint32_t name_bytes;      // filename length in bytes
    uint64_t content_bytes;   // raw content size in bytes
};

struct ArchiveHeader {
    uint32_t file_count = 0;
    uint32_t tree_bits = 0;   // exact bit length of the tree blob
    std::vector<FileEntry> entries;
};

constexpr char MAGIC[4] = {'T', 'O', 'M', '1'};

// Serialize: magic + file_count + tree_bits + per-file entries (all LE).
// Returns the header size in bytes (callers can fseek back if needed).
size_t write_header(std::ostream &out, const ArchiveHeader &h);

// Parse: reads magic, file_count, tree_bits, entries.
// Throws runtime_error on bad magic / truncated header.
ArchiveHeader read_header(std::istream &in);

// Read the tree blob (tree_bits bits, zero-padded to byte boundary) and
// return it as a queue<bool> (MSB-first) for the HuffmanTree ctor.
std::queue<bool> read_tree_bits(std::istream &in, uint32_t tree_bits);
```

## archive.cpp — required behavior

`write_header(out, h)`:
- Write `MAGIC` (4 bytes).
- `write_le(out, h.file_count)` (uint32), `write_le(out, h.tree_bits)` (uint32).
- For each entry: `write_le(out, name_bytes)` (uint32),
  `write_le(out, content_bytes)` (uint64).
- Return total bytes written (4 + 4 + 4 + 12 * file_count).

`read_header(in)`:
- Read 4 bytes, compare to `MAGIC`, throw `runtime_error("bad magic")` on mismatch.
- `read_le` file_count, tree_bits.
- Sanity cap: if `file_count > 100000000` throw (corrupt file guard).
- Read `file_count` entries.
- The stream must be left positioned right after the header, i.e. at the
  start of the tree blob.

`read_tree_bits(in, tree_bits)`:
- Read `tree_bits` bits MSB-first (a small local loop over
  `in.get()`, or a tiny fixed buffer) into a `std::queue<bool>`.
- The tree blob is zero-padded to the byte boundary, so after reading
  exactly `tree_bits` bits the stream sits at a byte boundary. If
  `tree_bits % 8 != 0`, skip the remaining pad bits
  (`tree_bits % 8` bits) of the last byte.
- Return the queue (feeds `HuffmanTree(queue<bool>)`).

## Verification (standalone)

Throwaway test: build a header with 2 entries, write to a temp file,
`seekg(0)`, read back, assert all fields equal and stream is positioned
at the tree blob. Delete test.
