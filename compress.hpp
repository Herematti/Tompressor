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
