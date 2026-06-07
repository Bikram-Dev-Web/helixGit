// sha1.cpp — SHA-1 implementation using OpenSSL EVP API

#include "sha1.hpp"

#include <fstream>
#include <stdexcept>
#include <vector>

#include <openssl/evp.h>

#include "hex.hpp"

// ── helpers ───────────────────────────────────────────────────────────────────

namespace {

/// RAII wrapper for EVP_MD_CTX.
struct EvpCtxGuard {
    EVP_MD_CTX* ctx;
    explicit EvpCtxGuard() : ctx(EVP_MD_CTX_new()) {
        if (!ctx) throw std::runtime_error("EVP_MD_CTX_new failed");
    }
    ~EvpCtxGuard() { EVP_MD_CTX_free(ctx); }
    EvpCtxGuard(const EvpCtxGuard&)            = delete;
    EvpCtxGuard& operator=(const EvpCtxGuard&) = delete;
};

} // namespace

// ── public API ────────────────────────────────────────────────────────────────

std::array<uint8_t, 20> sha1_bytes(std::span<const uint8_t> data) {
    EvpCtxGuard g;
    if (EVP_DigestInit_ex(g.ctx, EVP_sha1(), nullptr) != 1)
        throw std::runtime_error("EVP_DigestInit_ex failed");
    if (EVP_DigestUpdate(g.ctx, data.data(), data.size()) != 1)
        throw std::runtime_error("EVP_DigestUpdate failed");

    std::array<uint8_t, 20> out{};
    unsigned int len = 20;
    if (EVP_DigestFinal_ex(g.ctx, out.data(), &len) != 1)
        throw std::runtime_error("EVP_DigestFinal_ex failed");
    return out;
}

std::string sha1_hex(std::span<const uint8_t> data) {
    return to_hex(sha1_bytes(data));
}

std::string sha1_hex_of_file(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open file: " + p.string());

    EvpCtxGuard g;
    if (EVP_DigestInit_ex(g.ctx, EVP_sha1(), nullptr) != 1)
        throw std::runtime_error("EVP_DigestInit_ex failed");

    constexpr std::size_t BUFSIZE = 65536;
    std::vector<char> buf(BUFSIZE);
    while (f.read(buf.data(), static_cast<std::streamsize>(BUFSIZE)) || f.gcount() > 0) {
        auto n = static_cast<std::size_t>(f.gcount());
        if (EVP_DigestUpdate(g.ctx, buf.data(), n) != 1)
            throw std::runtime_error("EVP_DigestUpdate failed");
    }

    std::array<uint8_t, 20> out{};
    unsigned int len = 20;
    if (EVP_DigestFinal_ex(g.ctx, out.data(), &len) != 1)
        throw std::runtime_error("EVP_DigestFinal_ex failed");
    return to_hex(out);
}
