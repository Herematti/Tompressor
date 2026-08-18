# Tompressor streaming refactor — overview

Goal: never hold file contents (or the whole compressed bitstream) in RAM.
Use streaming I/O, a two-pass compression, and a new binary archive format
with an explicit file count (no overflow padding).

No backwards compatibility with old `.tom` files is required.
No obligation to keep dead code around — delete what is replaced.

## Build & run (verify each step)

```sh
g++ *.cpp -o tom.exe -O3
./tom.exe -h
```

Run the binary only via relative path (`./tom.exe ...`), always with an argument.

## New archive format (replaces everything)

All integers little-endian. Bits are MSB-first.

```
Offset 0:  magic  "TOM1"                 (4 bytes)
Offset 4:  uint32 file_count
Offset 8:  uint32 tree_bits               (exact bit length of tree blob)
           tree blob: tree_bits bits, MSB-first, zero-padded to byte boundary
           (tree blob uses the EXISTING HuffmanTree::binary_tree() encoding)
For each file i in 0..file_count-1:
           uint32 name_bytes               (filename length in BYTES)
           uint64 content_bytes            (content length in BYTES, raw size)
Payload (one continuous MSB-first bitstream, zero-padded to byte boundary):
           for each file i:
             [huffman bits of filename bytes][huffman bits of content bytes]
```

Key property: the decoder knows exactly how many bytes to decode per file
(`name_bytes`, `content_bytes`), so no size patching and no overflow field.
The file count ends the header. Padding is always zero bits.

## File map after refactor

| File | Status |
|---|---|
| `bitstream.hpp/.cpp` | NEW — `BitWriter`, `BitReader`, LE helpers |
| `fileio.hpp/.cpp` | NEW — chunked `FileReader`, streaming frequency scan |
| `archive.hpp/.cpp` | NEW — format constants, header (de)serialization |
| `compress.hpp/.cpp` | NEW — two-pass compress entry point |
| `decompress.hpp/.cpp` | NEW — streaming decompress entry point |
| `HuffmanTree.hpp/.cpp` | MODIFY — uint64 frequencies, incremental decode, public root |
| `MinHeap.hpp/.cpp` | MODIFY — uint64 frequencies |
| `main.cpp` | MODIFY — wire new flow, keep CLI contract |
| `progressbar.cpp/.hpp` | KEEP as-is |
| `secret.cpp/.hpp` | KEEP as-is |
| `open_file.cpp/.hpp` | DELETE (replaced by `fileio`) |
| `map_bytes.cpp/.hpp` | DELETE (replaced by streaming scan) |
| `generate_binary.cpp/.hpp` | DELETE (replaced by `compress`) |
| `uncompress.cpp/.hpp` | DELETE (replaced by `decompress`) |
| `write_file.cpp/.hpp` | DELETE (use `ofstream` directly in new modules) |

## CLI contract (unchanged)

- `-c <output> <file1> ...` → writes `<output>.tom` (extension appended)
- `-x <archive.tom> <dir>` → dir must already exist
- `-h`, `-o` unchanged
- Prints original/compressed sizes and compression % on compress (keep these lines)

## Step index (implement in order; each step is self-contained)

1. `01-bitstream.md` — BitWriter / BitReader / LE helpers
2. `02-fileio.md` — chunked FileReader + streaming frequency scan
3. `03-huffmantree.md` — uint64 frequencies, incremental decode, public root
4. `04-archive.md` — header (de)serialization per the format above
5. `05-compress.md` — two-pass compress
6. `06-decompress.md` — streaming decompress
7. `07-main.md` — rewire `main.cpp`, delete old files
8. `08-verify.md` — build + round-trip + sanity checks

Steps 1–4 touch disjoint files and are independent of each other.
Step 5 needs 1–4. Step 6 needs 1, 3, 4. Step 7 needs 5, 6.
