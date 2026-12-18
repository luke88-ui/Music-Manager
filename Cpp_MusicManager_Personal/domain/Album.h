
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

namespace music::domain
{
    struct Album
    {
        std::int64_t id;
        std::string title;
        std::string artistName;
        std::optional<int> releaseYear;

        Album(std::int64_t albumId, std::string albumTitle,
              std::string albumArtistName,
              std::optional<int> albumReleaseYear = std::nullopt)
            : id(albumId),
              title(std::move(albumTitle)),
              artistName(std::move(albumArtistName)),
              releaseYear(albumReleaseYear)
        {
        }
    };
}
