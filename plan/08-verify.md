# Step 8: build + verify  DONE

All steps done. Build and prove the round-trip works with bounded memory.

## Result (verified 2026-08-20)

- `g++ *.cpp -o tom.exe -O3` — builds clean, no errors/warnings.
- Small round-trip: `A_OK` `B_OK` `E_OK` (empty file included).
- Large round-trip (~2 MiB): `BIG_OK`.
- `-h`, `-o` unchanged (easter egg intact).
- No old in-memory representation: `rg` for `vector<vector<uint8_t>>`,
  `find_by_path`, `final_binary|map_bytes|open_file|uncompress\(|write_files`
  → no matches in live `.cpp`.
- Memory sanity (inspection): compress reads 64 KiB chunks, `BitWriter`
  block-flushed per chunk; decompress holds one 64 KiB buffer + one filename;
  `BitReader` uses a bounded 1 MiB sliding window. No full file in RAM.

## Build

```sh
g++ *.cpp -o tom.exe -O3
```

Must compile with no errors. (A few unused-function warnings are fine;
the old `HuffmanTree`/`MinHeap` debug methods may still be referenced by
nothing — that's OK, do not fail on warnings.)

## Functional round-trip (small)

```sh
mkdir -p out && rm -f out/*
echo "hello tom" > a.txt
echo "world" > b.txt
: > empty.bin                      # empty file
./tom.exe -c arch a.txt b.txt empty.bin
./tom.exe -x arch.tom out
diff a.txt out/a.txt && echo A_OK
diff b.txt out/b.txt && echo B_OK
diff empty.bin out/empty.bin && echo E_OK
```

All three `diff`s must succeed (empty file included).

## Round-trip (larger, mixed content)

```sh
# ~2 MiB of pseudo-random data (not in git; generated locally)
head -c 2000000 /dev/urandom > big.bin
./tom.exe -c bigarch a.txt b.txt big.bin
./tom.exe -x bigarch.tom out
diff big.bin out/big.bin && echo BIG_OK
```

## Easter egg + help still work

```sh
./tom.exe -h
./tom.exe -o
```

`-o` must still print the ASCII art (do not touch `secret.cpp`).

## Memory sanity (the actual point of the refactor)

Confirm by inspection, not by a tool:

- `compress.cpp` never holds a whole file: it reads via `FileReader`
  64 KiB chunks and a `uint64_t freq[256]`. The only growing buffer is
  `BitWriter` (compressed output). If `BitWriter` is left un-flushed,
  that is the compressed size, not the source size — acceptable, but a
  large source will still build a large `BitWriter` buffer. **If the
  source files can be large, block-flush `BitWriter` to the stream**
  (see step 5 note) so memory is bounded by the chunk, not the file.
- `decompress.cpp` holds at most a 64 KiB content buffer plus one decoded
  filename. No `vector<vector<uint8_t>>` of contents anywhere.
- No file's full content is ever materialized in RAM on either path.

## Optional: confirm no old in-memory representation remains

```sh
rg "vector<vector<uint8_t>>" --type cpp
rg "find_by_path" --type cpp
rg "final_binary|map_bytes|open_file|uncompress\(|write_files" --type cpp
```

Expected: no matches in the live code (only possibly in `plan/` markdown,
which is not compiled).

## Done criteria

- `g++ *.cpp -o tom.exe -O3` builds clean.
- Small + large round-trips pass with `diff`.
- `-h`, `-o` unchanged.
- No source-file content is held fully in RAM on either path.
