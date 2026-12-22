
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace music::domain
{
    struct Album
    {
        std::int64_t id;
        std::string title;
        std::string artistName;
        std::optional<int> releaseYear;
        std::vector<std::int64_t> genreIds;
        std::vector<std::int64_t> moodTagIds;

        Album(std::int64_t albumId, std::string albumTitle,
              std::string albumArtistName,
              std::optional<int> albumReleaseYear = std::nullopt)
            : id(albumId),
              title(std::move(albumTitle)),
              artistName(std::move(albumArtistName)),
              releaseYear(albumReleaseYear),
              genreIds(),
              moodTagIds()
        {
        }
    };
}
