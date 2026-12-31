#pragma once

#include "domain/MusicCollection.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace music::domain
{
    class ListeningCollection;
}

namespace music::application
{
    enum class EntityIdType
    {
        Album,
        Artist,
        Genre,
        MoodTag,
        Song
    };

    class IdAllocator
    {
    public:
        explicit IdAllocator(const domain::MusicCollection& musicCollection);
        IdAllocator(
            const domain::MusicCollection& musicCollection,
            const domain::ListeningCollection& listeningCollection);

        IdAllocator(const IdAllocator&) = delete;
        IdAllocator& operator=(const IdAllocator&) = delete;

        std::optional<std::int64_t> nextId(EntityIdType type);
        void observeExisting(EntityIdType type, std::int64_t id);

    private:
        struct Sequence
        {
            std::int64_t nextValue = 1;
            bool exhausted = false;
        };

        std::array<Sequence, 5> sequences_;

        static std::size_t indexFor(EntityIdType type);
        void seedFromMusicCollection(
            const domain::MusicCollection& musicCollection);
        void seedFromListeningCollection(
            const domain::ListeningCollection& listeningCollection);
    };
}
