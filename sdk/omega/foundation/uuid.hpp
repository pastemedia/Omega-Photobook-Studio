// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace omega {

using Uuid = std::array<uint8_t, 16>;

Uuid generate_uuid_v4();
std::string uuid_to_string(const Uuid& id);
std::optional<Uuid> uuid_from_string(std::string_view text);

struct UuidHash {
    std::size_t operator()(const Uuid& id) const noexcept {
        std::size_t h = 14695981039346656037ULL;
        for (uint8_t b : id) {
            h ^= static_cast<std::size_t>(b);
            h *= 1099511628211ULL;
        }
        return h;
    }
};

} // namespace omega
