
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
        std::vector<std::int64_t> artistIds;
        std::optional<int> releaseYear;
        std::vector<std::int64_t> genreIds;
        std::vector<std::int64_t> moodTagIds;

        Album(std::int64_t albumId, std::string albumTitle,
              std::vector<std::int64_t> albumArtistIds,
              std::optional<int> albumReleaseYear = std::nullopt)
            : id(albumId),
              title(std::move(albumTitle)),
              artistIds(std::move(albumArtistIds)),
              releaseYear(albumReleaseYear),
              genreIds(),
              moodTagIds()
        {
        }
    };
}
