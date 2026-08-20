#include "decompress.hpp"
#include "archive.hpp"
#include "bitstream.hpp"
#include "HuffmanTree.hpp"
#include "progressbar.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace
{
    constexpr size_t kBufSize = 64u << 10; // 64 KiB
}

void decompress(const std::string &archive, const std::string &dir)
{
    std::ifstream in(archive, std::ios::binary);
    if (!in)
        throw std::runtime_error("failed to open archive " + archive);

    ArchiveHeader h = read_header(in);
    std::queue<bool> tb = read_tree_bits(in, h.tree_bits);
    HuffmanTree tree(tb);
    HuffmanTree::Decoder dec(tree);
    // `in` is now at the start of the payload.

    if (h.file_count == 0)
    {
        std::cout << "\nuncompression succesful\n\n";
        return;
    }

    // The header stores byte lengths, not bit lengths, so the exact payload
    // bit count is not known up front. Use the file size as an upper bound;
    // the decoder stops after the last entry and never reads past it.
    const size_t payload_start = static_cast<size_t>(in.tellg());
    in.seekg(0, std::ios::end);
    const size_t total_bits = (static_cast<size_t>(in.tellg()) - payload_start) * 8;
    in.seekg(payload_start, std::ios::beg);
    BitReader br(in, total_bits);

    // Progress is measured in decoded bytes (names + contents); the header
    // stores exact byte lengths for every entry, so the total is known.
    uint64_t total_bytes = 0;
    for (uint32_t i = 0; i < h.file_count; i++)
        total_bytes += h.entries[i].name_bytes + h.entries[i].content_bytes;

    uint64_t done_bytes = 0;
    progressbar_start("Uncompressing", total_bytes);
    for (uint32_t i = 0; i < h.file_count; i++)
    {
        // Filename: exactly name_bytes bytes.
        std::string name;
        name.resize(h.entries[i].name_bytes);
        for (size_t j = 0; j < name.size(); j++)
        {
            uint8_t b;
            while (!dec.step(br.read_bit(), b))
                ; // keep feeding bits until a full code decodes to a byte
            name[j] = static_cast<char>(b);
        }
        done_bytes += h.entries[i].name_bytes;
        progressbar_update(done_bytes);

        // Content: exactly content_bytes bytes, decoded into a 64 KiB
        // buffer and written in one shot per fill — never more than one
        // buffer in RAM.
        std::ofstream fo(dir + "/" + name, std::ios::binary);
        if (!fo)
            throw std::runtime_error("failed to open output file " + dir + "/" + name);

        uint8_t buf[kBufSize];
        uint64_t left = h.entries[i].content_bytes;
        while (left > 0)
        {
            const size_t want = left > kBufSize ? kBufSize : static_cast<size_t>(left);
            size_t got = 0;
            while (got < want)
            {
                uint8_t b;
                if (dec.step(br.read_bit(), b))
                    buf[got++] = b;
            }
            fo.write(reinterpret_cast<char *>(buf), static_cast<std::streamsize>(want));
            left -= want;
            done_bytes += want;
            progressbar_update(done_bytes);
        }
        fo.close();
        if (!fo)
            throw std::runtime_error("failed to write output file " + dir + "/" + name);
    }
    progressbar_finish();

    std::cout << "\nuncompression succesful\n\n";
}