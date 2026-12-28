#include "ListeningService.h"

#include <chrono>
#include <stdexcept>
#include <utility>

namespace music::application
{
    namespace
    {
        bool resolveMoodNameSnapshots(
            const domain::MusicCollection& musicCollection,
            const std::vector<std::int64_t>& moodTagIds,
            std::vector<std::string>& moodNameSnapshots)
        {
            moodNameSnapshots.clear();
            moodNameSnapshots.reserve(moodTagIds.size());

            for (std::int64_t moodTagId : moodTagIds)
            {
                const auto moodTag = musicCollection.findMoodTag(moodTagId);
                if (!moodTag.has_value())
                {
                    return false;
                }

                moodNameSnapshots.push_back(moodTag->displayName);
            }

            return true;
        }

        RecordListenResult mapAddResult(domain::AddListeningEntryResult result)
        {
            switch (result)
            {
            case domain::AddListeningEntryResult::Added:
                return RecordListenResult::Recorded;
            case domain::AddListeningEntryResult::DuplicateId:
                return RecordListenResult::DuplicateId;
            case domain::AddListeningEntryResult::InvalidRating:
                return RecordListenResult::InvalidRating;
            case domain::AddListeningEntryResult::DuplicateMoodTagId:
                return RecordListenResult::DuplicateMoodTagId;
            case domain::AddListeningEntryResult::MoodNameSnapshotCountMismatch:
                return RecordListenResult::MoodNameSnapshotCountMismatch;
            }

            throw std::logic_error("Unknown AddListeningEntryResult value");
        }

        EditListeningEntryResult mapEditResult(
            domain::EditListeningEntryResult result)
        {
            switch (result)
            {
            case domain::EditListeningEntryResult::Edited:
                return EditListeningEntryResult::Edited;
            case domain::EditListeningEntryResult::ListeningEntryNotFound:
                return EditListeningEntryResult::ListeningEntryNotFound;
            case domain::EditListeningEntryResult::InvalidRating:
                return EditListeningEntryResult::InvalidRating;
            case domain::EditListeningEntryResult::DuplicateMoodTagId:
                return EditListeningEntryResult::DuplicateMoodTagId;
            case domain::EditListeningEntryResult::MoodNameSnapshotCountMismatch:
                return EditListeningEntryResult::MoodNameSnapshotCountMismatch;
            }

            throw std::logic_error("Unknown EditListeningEntryResult value");
        }
    }

    ListeningService::ListeningService(
        domain::MusicCollection& musicCollection,
        domain::ListeningCollection& listeningCollection)
        : musicCollection_(musicCollection),
          listeningCollection_(listeningCollection)
    {
    }

    RecordListenResult ListeningService::recordListen(
        std::int64_t entryId,
        std::int64_t albumId,
        std::optional<int> rating,
        std::vector<std::int64_t> moodTagIds,
        std::string notes)
    {
        const auto album = musicCollection_.findAlbum(albumId);
        if (!album.has_value())
        {
            return RecordListenResult::AlbumNotFound;
        }

        std::vector<std::string> artistNameSnapshots;
        artistNameSnapshots.reserve(album->artistIds.size());
        for (std::int64_t artistId : album->artistIds)
        {
            const auto artist = musicCollection_.findArtist(artistId);
            if (!artist.has_value())
            {
                return RecordListenResult::ArtistNotFound;
            }

            artistNameSnapshots.push_back(artist->displayName);
        }

        std::vector<std::string> moodNameSnapshots;
        if (!resolveMoodNameSnapshots(
            musicCollection_,
            moodTagIds,
            moodNameSnapshots))
        {
            return RecordListenResult::MoodTagNotFound;
        }

        domain::ListeningEntry entry(
            entryId,
            album->id,
            album->title,
            std::move(artistNameSnapshots),
            std::chrono::system_clock::now(),
            rating,
            std::move(moodTagIds),
            std::move(moodNameSnapshots),
            std::move(notes));

        return mapAddResult(listeningCollection_.addEntry(std::move(entry)));
    }

    std::optional<domain::ListeningEntry> ListeningService::findEntry(
        std::int64_t entryId) const
    {
        return listeningCollection_.findEntry(entryId);
    }

    std::vector<domain::ListeningEntry> ListeningService::getAllEntries() const
    {
        return listeningCollection_.getAllEntries();
    }

    EditListeningEntryResult ListeningService::editEntry(
        std::int64_t entryId,
        std::optional<int> rating,
        std::vector<std::int64_t> moodTagIds,
        std::string notes)
    {
        if (!listeningCollection_.findEntry(entryId).has_value())
        {
            return EditListeningEntryResult::ListeningEntryNotFound;
        }

        std::vector<std::string> moodNameSnapshots;
        if (!resolveMoodNameSnapshots(
            musicCollection_,
            moodTagIds,
            moodNameSnapshots))
        {
            return EditListeningEntryResult::MoodTagNotFound;
        }

        return mapEditResult(listeningCollection_.editEntry(
            entryId,
            rating,
            std::move(moodTagIds),
            std::move(moodNameSnapshots),
            std::move(notes)));
    }

    domain::RemoveListeningEntryResult ListeningService::removeEntry(
        std::int64_t entryId)
    {
        return listeningCollection_.removeEntry(entryId);
    }
}
