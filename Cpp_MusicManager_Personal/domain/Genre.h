#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace music::domain
{
    struct Genre
    {
        std::int64_t id;
        std::string displayName;

        Genre(std::int64_t genreId, std::string genreDisplayName)
            : id(genreId),
              displayName(std::move(genreDisplayName))
        {
        }
    };
}
