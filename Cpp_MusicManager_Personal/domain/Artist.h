#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace music::domain
{
    struct Artist
    {
        std::int64_t id;
        std::string displayName;

        Artist(std::int64_t artistId, std::string artistDisplayName)
            : id(artistId),
              displayName(std::move(artistDisplayName))
        {
        }
    };
}
