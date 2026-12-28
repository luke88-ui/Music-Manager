#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace music::domain
{
    struct ListeningEntry
    {
        std::int64_t id;
        std::int64_t albumId;
        std::string albumTitleSnapshot;
        std::vector<std::string> artistNameSnapshots;
        std::chrono::system_clock::time_point listenedAt;
        std::optional<int> rating;
        std::vector<std::int64_t> moodTagIds;
        std::vector<std::string> moodNameSnapshots;
        std::string notes;

        ListeningEntry(
            std::int64_t entryId,
            std::int64_t entryAlbumId,
            std::string entryAlbumTitleSnapshot,
            std::vector<std::string> entryArtistNameSnapshots,
            std::chrono::system_clock::time_point entryListenedAt,
            std::optional<int> entryRating = std::nullopt,
            std::vector<std::int64_t> entryMoodTagIds = {},
            std::vector<std::string> entryMoodNameSnapshots = {},
            std::string entryNotes = {})
            : id(entryId),
              albumId(entryAlbumId),
              albumTitleSnapshot(std::move(entryAlbumTitleSnapshot)),
              artistNameSnapshots(std::move(entryArtistNameSnapshots)),
              listenedAt(entryListenedAt),
              rating(entryRating),
              moodTagIds(std::move(entryMoodTagIds)),
              moodNameSnapshots(std::move(entryMoodNameSnapshots)),
              notes(std::move(entryNotes))
        {
        }
    };
}
