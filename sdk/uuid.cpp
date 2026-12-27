// SPDX-License-Identifier: GPL-3.0-or-later
#include "omega/foundation/uuid.hpp"

#include <array>
#include <random>

namespace omega {

namespace {
int hex_val(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return 10 + (c - 'a');
    }
    if (c >= 'A' && c <= 'F') {
        return 10 + (c - 'A');
    }
    return -1;
}
} // namespace

Uuid generate_uuid_v4() {
    thread_local std::mt19937_64 rng([] {
        std::random_device rd;
        return (static_cast<uint64_t>(rd()) << 32U) ^ static_cast<uint64_t>(rd());
    }());
    std::uniform_int_distribution<uint64_t> dist;
    const uint64_t a = dist(rng);
    const uint64_t b = dist(rng);
    Uuid out{};
    for (std::size_t i = 0; i < 8; ++i) {
        out[i] = static_cast<uint8_t>((a >> (56U - i * 8U)) & 0xFFU);
        out[8 + i] = static_cast<uint8_t>((b >> (56U - i * 8U)) & 0xFFU);
    }
    // RFC 4122 version 4 and variant 10xx
    out[6] = static_cast<uint8_t>((out[6] & 0x0FU) | 0x40U);
    out[8] = static_cast<uint8_t>((out[8] & 0x3FU) | 0x80U);
    return out;
}

std::string uuid_to_string(const Uuid& id) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string s;
    s.reserve(36);
    for (std::size_t i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            s.push_back('-');
        }
        s.push_back(kHex[(id[i] >> 4U) & 0x0FU]);
        s.push_back(kHex[id[i] & 0x0FU]);
    }
    return s;
}

std::optional<Uuid> uuid_from_string(std::string_view text) {
    if (text.size() != 36) {
        return std::nullopt;
    }
    if (text[8] != '-' || text[13] != '-' || text[18] != '-' || text[23] != '-') {
        return std::nullopt;
    }
    Uuid out{};
    std::size_t pos = 0;
    for (std::size_t i = 0; i < 16; ++i) {
        if (pos == 8 || pos == 13 || pos == 18 || pos == 23) {
            ++pos;
        }
        const int hi = hex_val(text[pos++]);
        const int lo = hex_val(text[pos++]);
        if (hi < 0 || lo < 0) {
            return std::nullopt;
        }
        out[i] = static_cast<uint8_t>((hi << 4) | lo);
    }
    return out;
}

} // namespace omega
