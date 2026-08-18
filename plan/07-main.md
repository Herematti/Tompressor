# Step 7: main — rewire CLI, delete old files

Modify `main.cpp`. Depends on steps 5 and 6.

## main.cpp changes

Keep the argument parsing, `-h` text, and `-o` easter egg exactly as they
are. Replace the `-c` and `-x` bodies:

**`-c <output> <file1> ...`**
```cpp
if (argc < 4) throw runtime_error("Not enough arguments given");
std::string target_path = argv[2];
std::vector<std::string> file_paths, file_names;
for (int i = 3; i < argc; i++) {
    file_paths.push_back(argv[i]);
    file_names.push_back(fs::path(argv[i]).filename().string());
}
auto stats = compress(file_paths, file_names, target_path);
uint64_t orig = stats.original_bits;
uint64_t comp = stats.compressed_bits;
cout << "original file length:   " << orig << " bits\n";
cout << "compressed file length: " << comp << " bits\n";
double compression = 100.0 * (comp ? comp : 1) / (orig ? orig : 1);
cout << "\nfile compressed to ~" << floor(compression) << "% of original size\n";
```
(Keep the exact same three output lines the old code prints. Guard the
divide-by-zero when compressing an archive of only empty files.)

**`-x <archive.tom> <directory>`**
```cpp
if (argc < 4) throw runtime_error("Not enough arguments given");
decompress(argv[2], argv[3]);
```

Remove now-unused includes (`open_file.hpp`, `map_bytes.hpp`,
`generate_binary.hpp`, `uncompress.hpp`, `write_file.hpp`, `HuffmanTree.hpp`
if unused) and add `#include "compress.hpp"` / `#include "decompress.hpp"`.
Keep `secret.hpp`, `progressbar.hpp` (progressbar is used inside
compress/decompress, not main — remove from main if so).

## Delete these files (and their headers)

- `open_file.cpp` / `open_file.hpp`
- `map_bytes.cpp` / `map_bytes.hpp`
- `generate_binary.cpp` / `generate_binary.hpp`
- `uncompress.cpp` / `uncompress.hpp`
- `write_file.cpp` / `write_file.hpp`

`progressbar.cpp/.hpp` and `secret.cpp/.hpp` stay unchanged.

## Resulting file list (compiled by `g++ *.cpp`)

`main.cpp`, `bitstream.cpp`, `fileio.cpp`, `archive.cpp`, `compress.cpp`,
`decompress.cpp`, `HuffmanTree.cpp`, `MinHeap.cpp`, `progressbar.cpp`,
`secret.cpp`.
