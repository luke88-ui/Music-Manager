#pragma once

#include "domain/ListeningCollection.h"
#include "domain/MusicCollection.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace music::application
{
    enum class RecordListenResult
    {
        Recorded,
        AlbumNotFound,
        ArtistNotFound,
        MoodTagNotFound,
        DuplicateId,
        InvalidRating,
        DuplicateMoodTagId,
        MoodNameSnapshotCountMismatch
    };

    enum class EditListeningEntryResult
    {
        Edited,
        ListeningEntryNotFound,
        MoodTagNotFound,
        InvalidRating,
        DuplicateMoodTagId,
        MoodNameSnapshotCountMismatch
    };

    class ListeningService
    {
    public:
        ListeningService(
            domain::MusicCollection& musicCollection,
            domain::ListeningCollection& listeningCollection);

        RecordListenResult recordListen(
            std::int64_t entryId,
            std::int64_t albumId,
            std::optional<int> rating = std::nullopt,
            std::vector<std::int64_t> moodTagIds = {},
            std::string notes = {});

        std::optional<domain::ListeningEntry> findEntry(
            std::int64_t entryId) const;
        std::vector<domain::ListeningEntry> getAllEntries() const;
        EditListeningEntryResult editEntry(
            std::int64_t entryId,
            std::optional<int> rating,
            std::vector<std::int64_t> moodTagIds,
            std::string notes);
        domain::RemoveListeningEntryResult removeEntry(std::int64_t entryId);

    private:
        domain::MusicCollection& musicCollection_;
        domain::ListeningCollection& listeningCollection_;
    };
}
