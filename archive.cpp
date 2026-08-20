#include "archive.hpp"
#include "bitstream.hpp"
#include <stdexcept>

size_t write_header(std::ostream &out, const ArchiveHeader &h)
{
    out.write(MAGIC, 4);
    write_le(out, h.file_count);
    write_le(out, h.tree_bits);
    for (const FileEntry &e : h.entries)
    {
        write_le(out, e.name_bytes);
        write_le(out, e.content_bytes);
    }
    if (!out)
        throw std::runtime_error("failed to write archive header");
    return 4u + 4u + 4u + 12u * h.entries.size();
}

ArchiveHeader read_header(std::istream &in)
{
    ArchiveHeader h;

    char magic[4];
    in.read(magic, 4);
    if (!in || magic[0] != MAGIC[0] || magic[1] != MAGIC[1] ||
        magic[2] != MAGIC[2] || magic[3] != MAGIC[3])
        throw std::runtime_error("bad magic");

    read_le(in, h.file_count);
    read_le(in, h.tree_bits);

    if (h.file_count > 100000000u)
        throw std::runtime_error("corrupt archive: implausible file count");

    h.entries.resize(h.file_count);
    for (uint32_t i = 0; i < h.file_count; i++)
    {
        read_le(in, h.entries[i].name_bytes);
        read_le(in, h.entries[i].content_bytes);
    }

    return h;
}

std::queue<bool> read_tree_bits(std::istream &in, uint32_t tree_bits)
{
    std::queue<bool> bits;

    uint32_t full_bytes = tree_bits / 8u;
    uint32_t rem = tree_bits % 8u;

    for (uint32_t i = 0; i < full_bytes; i++)
    {
        int c = in.get();
        if (c == std::char_traits<char>::eof())
            throw std::runtime_error("unexpected end of tree blob");
        uint8_t b = static_cast<uint8_t>(c);
        for (int j = 7; j >= 0; j--)
            bits.push((b >> j) & 1);
    }

    // Partial last byte: the first `rem` bits are data, the rest are zero
    // padding. Reading the whole byte consumes the padding too, leaving the
    // stream positioned at a byte boundary (start of the payload).
    if (rem)
    {
        int c = in.get();
        if (c == std::char_traits<char>::eof())
            throw std::runtime_error("unexpected end of tree blob");
        uint8_t b = static_cast<uint8_t>(c);
        for (int j = 7; j >= 8 - static_cast<int>(rem); j--)
            bits.push((b >> j) & 1);
    }

    return bits;
}
