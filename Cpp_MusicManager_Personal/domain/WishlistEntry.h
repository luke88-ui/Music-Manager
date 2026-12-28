#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace music::domain
{
    struct WishlistEntry
    {
        std::int64_t id;
        std::string albumTitle;
        std::vector<std::string> artistNames;
        std::optional<int> releaseYear;
        std::string notes;

        WishlistEntry(
            std::int64_t entryId,
            std::string entryAlbumTitle,
            std::vector<std::string> entryArtistNames = {},
            std::optional<int> entryReleaseYear = std::nullopt,
            std::string entryNotes = {})
            : id(entryId),
              albumTitle(std::move(entryAlbumTitle)),
              artistNames(std::move(entryArtistNames)),
              releaseYear(entryReleaseYear),
              notes(std::move(entryNotes))
        {
        }
    };
}
