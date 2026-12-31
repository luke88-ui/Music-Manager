#include "IdAllocator.h"

#include "domain/ListeningCollection.h"

#include <limits>
#include <stdexcept>

namespace music::application
{
    IdAllocator::IdAllocator(const domain::MusicCollection& musicCollection)
    {
        seedFromMusicCollection(musicCollection);
    }

    IdAllocator::IdAllocator(
        const domain::MusicCollection& musicCollection,
        const domain::ListeningCollection& listeningCollection)
    {
        seedFromMusicCollection(musicCollection);
        seedFromListeningCollection(listeningCollection);
    }

    std::optional<std::int64_t> IdAllocator::nextId(EntityIdType type)
    {
        Sequence& sequence = sequences_[indexFor(type)];
        if (sequence.exhausted)
        {
            return std::nullopt;
        }

        const std::int64_t allocatedId = sequence.nextValue;
        if (allocatedId == std::numeric_limits<std::int64_t>::max())
        {
            sequence.exhausted = true;
        }
        else
        {
            ++sequence.nextValue;
        }

        return allocatedId;
    }

    void IdAllocator::observeExisting(EntityIdType type, std::int64_t id)
    {
        if (id <= 0)
        {
            return;
        }

        Sequence& sequence = sequences_[indexFor(type)];
        if (sequence.exhausted || id < sequence.nextValue)
        {
            return;
        }

        if (id == std::numeric_limits<std::int64_t>::max())
        {
            sequence.exhausted = true;
            return;
        }

        sequence.nextValue = id + 1;
    }

    std::size_t IdAllocator::indexFor(EntityIdType type)
    {
        switch (type)
        {
        case EntityIdType::Album:
            return 0;
        case EntityIdType::Artist:
            return 1;
        case EntityIdType::Genre:
            return 2;
        case EntityIdType::MoodTag:
            return 3;
        case EntityIdType::Song:
            return 4;
        }

        throw std::invalid_argument("Unknown entity ID type");
    }

    void IdAllocator::seedFromMusicCollection(
        const domain::MusicCollection& musicCollection)
    {
        for (const domain::Album& album : musicCollection.getAllAlbums())
        {
            observeExisting(EntityIdType::Album, album.id);
        }

        for (const domain::Artist& artist : musicCollection.getAllArtists())
        {
            observeExisting(EntityIdType::Artist, artist.id);
        }

        for (const domain::Genre& genre : musicCollection.getAllGenres())
        {
            observeExisting(EntityIdType::Genre, genre.id);
        }

        for (const domain::MoodTag& moodTag : musicCollection.getAllMoodTags())
        {
            observeExisting(EntityIdType::MoodTag, moodTag.id);
        }

        for (const domain::Song& song : musicCollection.getAllSongs())
        {
            observeExisting(EntityIdType::Song, song.id);
        }
    }

    void IdAllocator::seedFromListeningCollection(
        const domain::ListeningCollection& listeningCollection)
    {
        for (const domain::ListeningEntry& entry
             : listeningCollection.getAllEntries())
        {
            observeExisting(EntityIdType::Album, entry.albumId);
            for (std::int64_t moodTagId : entry.moodTagIds)
            {
                observeExisting(EntityIdType::MoodTag, moodTagId);
            }
        }
    }
}
