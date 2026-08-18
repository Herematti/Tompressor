# Step 6: decompress — streaming decompression

Create `decompress.hpp` and `decompress.cpp`. Depends on steps 1, 3, 4.

## decompress.hpp

```cpp
#pragma once
#include <string>

// Extracts every entry into `dir` (which must already exist, per the CLI
// contract). `archive` is the full path to the .tom file as passed on
// the CLI. Prints a summary line like the old code.
void decompress(const std::string &archive, const std::string &dir);
```

## Algorithm (implement in decompress.cpp)

1. `std::ifstream in(archive, ios::binary);` — throw `runtime_error` if it
   does not open.
2. `ArchiveHeader h = read_header(in);` (stream is now at the tree blob).
3. `std::queue<bool> tb = read_tree_bits(in, h.tree_bits);`
   `HuffmanTree tree(tb);`
   `HuffmanTree::Decoder dec(tree);`
   After `read_tree_bits`, `in` is at the start of the payload.
4. `BitReader br(in, total_payload_bits);`
   The header stores byte lengths, not bit lengths, so the exact payload
   bit count is not known up front. Use the file size as an upper bound:
   ```
   size_t payload_start = in.tellg();      // stream is at payload start
   in.seekg(0, ios::end);
   size_t total_bits = (size_t)in.tellg() * 8 - payload_start * 8;
   in.seekg(payload_start, ios::beg);
   BitReader br(in, total_bits);
   ```
   Over-approximation is fine: the decoder stops after the last entry and
   never reads past it.
5. Loop i over `0 .. h.file_count - 1`:
   - **Name**: decode `h.entries[i].name_bytes` bytes with
     `dec.step(br.read_bit(), b)`, collect into a `std::string name`.
     (Throw if the decoder hits nullptr — corrupt archive.)
   - **Content**:
     ```
     std::ofstream fo(dir + "/" + name, ios::binary);
     uint64_t left = h.entries[i].content_bytes;
     uint8_t buf[65536];
     while (left > 0) {
         size_t want = left > sizeof(buf) ? sizeof(buf) : left;
         size_t got = 0;
         while (got < want) {
             uint8_t b;
             if (dec.step(br.read_bit(), b)) buf[got++] = b;
         }
         fo.write(reinterpret_cast<char*>(buf), want);
         left -= want;
     }
     ```
     (Inner loop: each decoded byte is one `step` that returned true;
     `want` bytes are decoded, then written in one `write` call.
     Bounded memory: 64 KiB buffer.)
   - `update_progressbar(i, h.file_count);` once per file
     (`generate_progressbar("UNCOMPRESSING")` before the loop,
     `force_finish_progressbar()` after — same as old code).
6. After the loop: `cout << "\nuncompression succesful\n\n";` (keep the
   same message).

## Notes

- No file content is ever fully in RAM (64 KiB buffer).
- Empty file → `content_bytes == 0` → create an empty output file and
  continue (the `while` loop just doesn't run; still open/close the file
  so the empty file exists on disk).
- Directory must exist (CLI contract); do not create it.
- If `h.file_count == 0`: print the success line and return (guard against
  an empty archive being a valid edge case).

## Verification (standalone)

Throwaway driver using step 5's output: decompress a 2-file archive into
a temp dir, `diff` each file against the original. Delete the driver.
