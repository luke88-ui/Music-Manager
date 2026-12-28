#pragma once

#include "domain/Album.h"
#include "domain/ListeningCollection.h"
#include "domain/MoodTag.h"
#include "domain/MusicCollection.h"

#include <chrono>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

namespace music::application
{
    enum class MoodDiscoveryStatus
    {
        Success,
        NoMoodTagsSelected,
        MoodTagNotFound
    };

    struct MoodDiscoveryMatch
    {
        domain::Album album;
        std::vector<domain::MoodTag> matchedMoodTags;
    };

    struct MoodDiscoveryResult
    {
        MoodDiscoveryStatus status;
        std::vector<MoodDiscoveryMatch> matches;
        std::optional<std::int64_t> unknownMoodTagId;
    };

    enum class AlbumRouletteStatus
    {
        Selected,
        NoAlbumsAvailable
    };

    struct AlbumRouletteResult
    {
        AlbumRouletteStatus status;
        std::optional<domain::Album> album;
    };

    enum class ForgottenGemsStatus
    {
        Success,
        InvalidThreshold
    };

    struct ForgottenGemsResult
    {
        ForgottenGemsStatus status;
        std::vector<domain::Album> albums;
    };

    class DiscoveryService
    {
    public:
        DiscoveryService(
            const domain::MusicCollection& musicCollection,
            const domain::ListeningCollection& listeningCollection);

        MoodDiscoveryResult discoverByMood(
            const std::vector<std::int64_t>& selectedMoodTagIds) const;
        AlbumRouletteResult spinAlbumRoulette();
        ForgottenGemsResult discoverForgottenGems(
            std::chrono::system_clock::duration revisitThreshold,
            std::chrono::system_clock::time_point asOf =
                std::chrono::system_clock::now()) const;

    private:
        const domain::MusicCollection& musicCollection_;
        const domain::ListeningCollection& listeningCollection_;
        std::mt19937_64 randomEngine_;
    };
}
