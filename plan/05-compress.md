# Step 5: compress — two-pass streaming compression

Create `compress.hpp` and `compress.cpp`. Depends on steps 1–4.

## compress.hpp

```cpp
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct CompressStats {
    uint64_t original_bits;
    uint64_t compressed_bits;
};

// Compresses `paths` into `output + ".tom"` (extension appended here,
// as before). Prints nothing except throwing on error; main prints stats.
// `names[i]` is the basename stored in the archive (main extracts it).
CompressStats compress(const std::vector<std::string> &paths,
                       const std::vector<std::string> &names,
                       const std::string &output);
```

## Algorithm (implement in compress.cpp)

**Pass 1 — count (no file content kept in RAM):**

1. `uint64_t freq[256] = {};`
2. For each file i:
   - `FileReader r(paths[i]);` → record `r.size()` as `content_bytes[i]`.
   - `accumulate_frequencies(paths[i], freq);`
   - For each byte in `names[i]`: `freq[(uint8_t)byte]++;`
     (names are included in the frequencies — same as old behavior.)
3. Guard: if all of `freq` is zero → `throw runtime_error("no data to compress")`.
4. Build the tree: for b in 0..255 with `freq[b] > 0`:
   `heap.addNode(freq[b], b);` then `HuffmanTree huffman(heap);`
5. `vector<bool> tree_blob = huffman.binary_tree();`
6. Build a fast code table from `huffman.map_tree()`:
   `uint64_t code[256]; uint8_t len[256];` (convert each `vector<bool>`
   code to a uint64 + length; symbols absent from the map get `len = 0` —
   this cannot happen for bytes actually present, but guard anyway:
   if a byte with `len == 0` is met during pass 2, throw).

**Write:**

7. `std::ofstream out(output + ".tom", ios::binary);` — throw on open failure.
8. Header: `ArchiveHeader h; h.file_count = paths.size();`
   `h.tree_bits = tree_blob.size();`
   `h.entries[i] = { names[i].size(), content_bytes[i] };`
   `size_t header_bytes = write_header(out, h);`
9. Tree blob: `BitWriter tw;` write each bit of `tree_blob` via
   `tw.write_bit`; `tw.flush(out);` (pads to byte boundary).
10. Payload: `BitWriter pw;`
    For each file i:
    - Name: for each byte in `names[i]`: `pw.write_bits(code[b], len[b]);`
    - Content: `FileReader r(paths[i]);` read in 64 KiB chunks from offset 0;
      for every byte: `pw.write_bits(code[b], len[b]);`
      Call `update_progressbar` once per chunk (base = total raw bytes).
    **Block-flush to bound memory:** after each 64 KiB content chunk, call
    `pw.flush_partial(out)` so the writer's buffer never grows with the
    file size (only the chunk does). Same for the tree blob (tiny, but
    flush it too for symmetry).
    `pw.flush(out);` at the very end (zero-pads the final partial byte).
11. `compressed_bits = (header_bytes + ceil(tree_blob.size()/8) + ceil(pw.bits_written()/8)) * 8;`
    `original_bits = 8 * sum(content_bytes);` (names excluded, as before).
    Return `{original_bits, compressed_bits}`.

Use `generate_progressbar("COMPRESSING")` before the payload loop and
`force_finish_progressbar()` after, same as the old code.

## Notes

- Empty file → `content_bytes = 0`, zero content bits. Fine.
- Single distinct byte overall → tree is the wrapper-root edge case from
  step 3; codes are 1 bit. Fine.
- Never store file contents or the payload in RAM: with the block-flush
  above, `BitWriter` holds at most one chunk's worth of compressed bytes
  plus one partial byte. Memory is bounded by the chunk size, not the
  file size.
- The old 8-bit name limit and 40-bit content limit are gone (header is
  uint32/uint64). No per-file size checks needed.

## Verification (standalone, before wiring main)

Throwaway driver: compress a small file + an empty file, dump the archive
with `xxd`, sanity-check magic/counts by hand. Delete the driver.
