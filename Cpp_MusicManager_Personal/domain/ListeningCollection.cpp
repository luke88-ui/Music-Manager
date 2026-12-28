#include "ListeningCollection.h"

#include <algorithm>
#include <utility>

namespace music::domain
{
    namespace
    {
        enum class EntryValidationResult
        {
            Valid,
            InvalidRating,
            DuplicateMoodTagId,
            MoodNameSnapshotCountMismatch
        };

        EntryValidationResult validateEntryMetadata(
            const std::optional<int>& rating,
            const std::vector<std::int64_t>& moodTagIds,
            const std::vector<std::string>& moodNameSnapshots)
        {
            if (rating.has_value() && (rating.value() < 1 || rating.value() > 5))
            {
                return EntryValidationResult::InvalidRating;
            }

            if (moodTagIds.size() != moodNameSnapshots.size())
            {
                return EntryValidationResult::MoodNameSnapshotCountMismatch;
            }

            for (std::size_t i = 0; i < moodTagIds.size(); ++i)
            {
                for (std::size_t j = 0; j < i; ++j)
                {
                    if (moodTagIds[i] == moodTagIds[j])
                    {
                        return EntryValidationResult::DuplicateMoodTagId;
                    }
                }
            }

            return EntryValidationResult::Valid;
        }
    }

    AddListeningEntryResult ListeningCollection::addEntry(ListeningEntry entry)
    {
        for (const ListeningEntry& existingEntry : entries_)
        {
            if (existingEntry.id == entry.id)
            {
                return AddListeningEntryResult::DuplicateId;
            }
        }

        switch (validateEntryMetadata(
            entry.rating,
            entry.moodTagIds,
            entry.moodNameSnapshots))
        {
        case EntryValidationResult::InvalidRating:
            return AddListeningEntryResult::InvalidRating;
        case EntryValidationResult::DuplicateMoodTagId:
            return AddListeningEntryResult::DuplicateMoodTagId;
        case EntryValidationResult::MoodNameSnapshotCountMismatch:
            return AddListeningEntryResult::MoodNameSnapshotCountMismatch;
        case EntryValidationResult::Valid:
            break;
        }

        entries_.push_back(std::move(entry));
        return AddListeningEntryResult::Added;
    }

    std::optional<ListeningEntry> ListeningCollection::findEntry(
        std::int64_t entryId) const
    {
        for (const ListeningEntry& entry : entries_)
        {
            if (entry.id == entryId)
            {
                return entry;
            }
        }

        return std::nullopt;
    }

    std::vector<ListeningEntry> ListeningCollection::getAllEntries() const
    {
        return entries_;
    }

    EditListeningEntryResult ListeningCollection::editEntry(
        std::int64_t entryId,
        std::optional<int> rating,
        std::vector<std::int64_t> moodTagIds,
        std::vector<std::string> moodNameSnapshots,
        std::string notes)
    {
        auto entry = std::find_if(
            entries_.begin(),
            entries_.end(),
            [entryId](const ListeningEntry& existingEntry)
            {
                return existingEntry.id == entryId;
            });

        if (entry == entries_.end())
        {
            return EditListeningEntryResult::ListeningEntryNotFound;
        }

        switch (validateEntryMetadata(rating, moodTagIds, moodNameSnapshots))
        {
        case EntryValidationResult::InvalidRating:
            return EditListeningEntryResult::InvalidRating;
        case EntryValidationResult::DuplicateMoodTagId:
            return EditListeningEntryResult::DuplicateMoodTagId;
        case EntryValidationResult::MoodNameSnapshotCountMismatch:
            return EditListeningEntryResult::MoodNameSnapshotCountMismatch;
        case EntryValidationResult::Valid:
            break;
        }

        entry->rating = rating;
        entry->moodTagIds = std::move(moodTagIds);
        entry->moodNameSnapshots = std::move(moodNameSnapshots);
        entry->notes = std::move(notes);
        return EditListeningEntryResult::Edited;
    }

    RemoveListeningEntryResult ListeningCollection::removeEntry(
        std::int64_t entryId)
    {
        auto entry = std::find_if(
            entries_.begin(),
            entries_.end(),
            [entryId](const ListeningEntry& existingEntry)
            {
                return existingEntry.id == entryId;
            });

        if (entry == entries_.end())
        {
            return RemoveListeningEntryResult::ListeningEntryNotFound;
        }

        entries_.erase(entry);
        return RemoveListeningEntryResult::Removed;
    }
}
