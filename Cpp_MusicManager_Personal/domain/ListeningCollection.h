#pragma once

#include "ListeningEntry.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace music::domain
{
    enum class AddListeningEntryResult
    {
        Added,
        DuplicateId,
        InvalidRating,
        DuplicateMoodTagId,
        MoodNameSnapshotCountMismatch
    };

    enum class EditListeningEntryResult
    {
        Edited,
        ListeningEntryNotFound,
        InvalidRating,
        DuplicateMoodTagId,
        MoodNameSnapshotCountMismatch
    };

    enum class RemoveListeningEntryResult
    {
        Removed,
        ListeningEntryNotFound
    };

    class ListeningCollection
    {
    private:
        std::vector<ListeningEntry> entries_;

    public:
        AddListeningEntryResult addEntry(ListeningEntry entry);
        std::optional<ListeningEntry> findEntry(std::int64_t entryId) const;
        std::vector<ListeningEntry> getAllEntries() const;
        EditListeningEntryResult editEntry(
            std::int64_t entryId,
            std::optional<int> rating,
            std::vector<std::int64_t> moodTagIds,
            std::vector<std::string> moodNameSnapshots,
            std::string notes);
        RemoveListeningEntryResult removeEntry(std::int64_t entryId);
    };
}
