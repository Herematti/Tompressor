#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <fstream>
#include <queue>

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
