// zlib_utils.cpp — zlib compress / decompress implementations

#include "zlib_utils.hpp"

#include <fstream>
#include <stdexcept>

#include <zlib.h>

// ── compress ──────────────────────────────────────────────────────────────────

std::vector<uint8_t> zlib_compress(std::span<const uint8_t> input) {
    // Upper bound for compressed size (zlib guarantee).
    uLongf bound = compressBound(static_cast<uLong>(input.size()));
    std::vector<uint8_t> out(bound);

    // Z_BEST_SPEED matches git's default compression level.
    z_stream zs{};
    zs.next_in   = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(input.data()));
    zs.avail_in  = static_cast<uInt>(input.size());
    zs.next_out  = reinterpret_cast<Bytef*>(out.data());
    zs.avail_out = static_cast<uInt>(bound);

    if (deflateInit(&zs, Z_BEST_SPEED) != Z_OK)
        throw std::runtime_error("zlib deflateInit failed");

    int ret = deflate(&zs, Z_FINISH);
    deflateEnd(&zs);

    if (ret != Z_STREAM_END)
        throw std::runtime_error("zlib deflate failed (ret=" + std::to_string(ret) + ")");

    out.resize(zs.total_out);
    return out;
}

// ── decompress ────────────────────────────────────────────────────────────────

std::vector<uint8_t> zlib_decompress(std::span<const uint8_t> input) {
    // Start with a reasonable guess; grow if needed.
    std::vector<uint8_t> out;
    out.resize(input.size() * 4 + 1024);

    z_stream zs{};
    zs.next_in  = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(input.data()));
    zs.avail_in = static_cast<uInt>(input.size());

    if (inflateInit(&zs) != Z_OK)
        throw std::runtime_error("zlib inflateInit failed");

    int ret = Z_OK;
    while (ret == Z_OK) {
        if (zs.total_out >= out.size())
            out.resize(out.size() * 2);

        zs.next_out  = reinterpret_cast<Bytef*>(out.data() + zs.total_out);
        zs.avail_out = static_cast<uInt>(out.size() - zs.total_out);

        ret = inflate(&zs, Z_NO_FLUSH);
    }

    inflateEnd(&zs);

    if (ret != Z_STREAM_END)
        throw std::runtime_error("zlib inflate failed (ret=" + std::to_string(ret) + ")");

    out.resize(zs.total_out);
    return out;
}

// ── decompress from file ──────────────────────────────────────────────────────

std::vector<uint8_t> zlib_decompress_file(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open file: " + p.string());

    std::vector<uint8_t> raw(
        (std::istreambuf_iterator<char>(f)),
        std::istreambuf_iterator<char>());

    return zlib_decompress(raw);
}
