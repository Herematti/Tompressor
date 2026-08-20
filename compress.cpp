#include "compress.hpp"
#include "archive.hpp"
#include "bitstream.hpp"
#include "fileio.hpp"
#include "HuffmanTree.hpp"
#include "progressbar.hpp"

#include <fstream>
#include <stdexcept>
#include <vector>

namespace
{
constexpr size_t kChunkSize = 64u << 10;  // 64 KiB
}

CompressStats compress(const std::vector<std::string> &paths,
                       const std::vector<std::string> &names,
                       const std::string &output)
{
    if (paths.size() != names.size())
        throw std::runtime_error("paths and names size mismatch");

    // ---- Pass 1: count frequencies (no file content kept in RAM) ----

    uint64_t freq[256] = {};

    std::vector<uint64_t> content_bytes(paths.size());
    for (size_t i = 0; i < paths.size(); i++)
    {
        FileReader r(paths[i]);
        content_bytes[i] = r.size();
        r.close();

        accumulate_frequencies(paths[i], freq);

        for (char c : names[i])
            freq[static_cast<uint8_t>(c)]++;
    }

    bool any = false;
    for (uint64_t f : freq)
        any = any || (f > 0);
    if (!any)
        throw std::runtime_error("no data to compress");

    MinHeap heap;
    for (int b = 0; b < 256; b++)
        if (freq[b] > 0)
            heap.addNode(freq[b], static_cast<uint8_t>(b));

    HuffmanTree huffman(heap);

    std::vector<bool> tree_blob = huffman.binary_tree();

    // Fast code table: byte -> (code bits, code length).
    uint64_t code[256] = {};
    uint8_t len[256] = {};
    for (const auto &kv : huffman.map_tree())
    {
        const std::vector<bool> &bits = kv.second;
        if (bits.size() > 64)
            throw std::runtime_error("huffman code too long");
        uint64_t c = 0;
        for (bool bit : bits)
            c = (c << 1) | static_cast<uint64_t>(bit);
        code[kv.first] = c;
        len[kv.first] = static_cast<uint8_t>(bits.size());
    }

    // Track total payload bits ourselves: flush_partial() (used below to bound
    // memory) clears the writer's buffer, so bits_written() no longer reflects
    // the running total. len[b] is exact per emitted byte.
    uint64_t payload_bits_total = 0;
    auto emit_byte = [&](BitWriter &w, uint8_t b)
    {
        if (len[b] == 0)
            throw std::runtime_error("byte missing from huffman code table");
        w.write_bits(code[b], len[b]);
        payload_bits_total += len[b];
    };

    // ---- Write ----

    std::ofstream out(output + ".tom", std::ios::binary);
    if (!out)
        throw std::runtime_error("failed to open output file " + output + ".tom");

    ArchiveHeader h;
    h.file_count = static_cast<uint32_t>(paths.size());
    h.tree_bits = static_cast<uint32_t>(tree_blob.size());
    h.entries.resize(paths.size());
    for (size_t i = 0; i < paths.size(); i++)
        h.entries[i] = { static_cast<uint32_t>(names[i].size()), content_bytes[i] };
    size_t header_bytes = write_header(out, h);

    // Tree blob: exact tree_bits bits, zero-padded to the byte boundary.
    {
        BitWriter tw;
        for (bool bit : tree_blob)
            tw.write_bit(bit);
        tw.flush(out);
    }

    // Payload: names + contents, MSB-first, block-flushed per chunk.
    uint64_t total_raw = 0;
    for (uint64_t n : content_bytes)
        total_raw += n;

    BitWriter pw;
    uint64_t progress = 0;
    generate_progressbar("COMPRESSING");
    for (size_t i = 0; i < paths.size(); i++)
    {
        for (char c : names[i])
            emit_byte(pw, static_cast<uint8_t>(c));

        FileReader r(paths[i]);
        std::vector<uint8_t> chunk(kChunkSize);
        uint64_t pos = 0;
        while (pos < content_bytes[i])
        {
            size_t got = r.read(chunk.data(), chunk.size(), pos);
            if (got == 0)
                throw std::runtime_error("failed to read file " + paths[i]);
            for (size_t j = 0; j < got; j++)
                emit_byte(pw, chunk[j]);
            pos += got;
            progress += got;
            update_progressbar(static_cast<int>(progress),
                               static_cast<int>(total_raw));
            pw.flush_partial(out);
        }
        r.close();
    }
    size_t payload_bits = static_cast<size_t>(payload_bits_total);
    pw.flush(out);
    force_finish_progressbar();

    CompressStats stats;
    stats.original_bits = 8 * total_raw;
    stats.compressed_bits =
        (static_cast<uint64_t>(header_bytes) +
         (tree_blob.size() + 7) / 8 +
         (payload_bits + 7) / 8) * 8;
    return stats;
}
