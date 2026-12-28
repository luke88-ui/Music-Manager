#include "DiscoveryService.h"

#include <algorithm>
#include <random>
#include <unordered_map>
#include <utility>

namespace music::application
{
    DiscoveryService::DiscoveryService(
        const domain::MusicCollection& musicCollection,
        const domain::ListeningCollection& listeningCollection)
        : musicCollection_(musicCollection),
          listeningCollection_(listeningCollection),
          randomEngine_(std::random_device{}())
    {
    }

    MoodDiscoveryResult DiscoveryService::discoverByMood(
        const std::vector<std::int64_t>& selectedMoodTagIds) const
    {
        if (selectedMoodTagIds.empty())
        {
            return {
                MoodDiscoveryStatus::NoMoodTagsSelected,
                {},
                std::nullopt
            };
        }

        std::vector<domain::MoodTag> resolvedMoodTags;
        resolvedMoodTags.reserve(selectedMoodTagIds.size());

        for (std::int64_t moodTagId : selectedMoodTagIds)
        {
            const auto moodTag = musicCollection_.findMoodTag(moodTagId);
            if (!moodTag.has_value())
            {
                return {
                    MoodDiscoveryStatus::MoodTagNotFound,
                    {},
                    moodTagId
                };
            }

            if (std::find_if(
                resolvedMoodTags.begin(),
                resolvedMoodTags.end(),
                [moodTagId](const domain::MoodTag& resolvedMoodTag)
                {
                    return resolvedMoodTag.id == moodTagId;
                }) == resolvedMoodTags.end())
            {
                resolvedMoodTags.push_back(*moodTag);
            }
        }

        std::vector<MoodDiscoveryMatch> matches;
        const std::vector<domain::Album> albums =
            musicCollection_.getAllAlbums();

        for (const domain::Album& album : albums)
        {
            std::vector<domain::MoodTag> matchedMoodTags;
            for (const domain::MoodTag& moodTag : resolvedMoodTags)
            {
                if (std::find(
                    album.moodTagIds.begin(),
                    album.moodTagIds.end(),
                    moodTag.id) != album.moodTagIds.end())
                {
                    matchedMoodTags.push_back(moodTag);
                }
            }

            if (!matchedMoodTags.empty())
            {
                matches.push_back({
                    album,
                    std::move(matchedMoodTags)
                });
            }
        }

        return {
            MoodDiscoveryStatus::Success,
            std::move(matches),
            std::nullopt
        };
    }

    AlbumRouletteResult DiscoveryService::spinAlbumRoulette()
    {
        const std::vector<domain::Album> albums =
            musicCollection_.getAllAlbums();
        if (albums.empty())
        {
            return {
                AlbumRouletteStatus::NoAlbumsAvailable,
                std::nullopt
            };
        }

        std::uniform_int_distribution<std::size_t> albumIndexDistribution(
            0,
            albums.size() - 1);
        const std::size_t selectedIndex =
            albumIndexDistribution(randomEngine_);

        return {
            AlbumRouletteStatus::Selected,
            albums[selectedIndex]
        };
    }

    ForgottenGemsResult DiscoveryService::discoverForgottenGems(
        std::chrono::system_clock::duration revisitThreshold,
        std::chrono::system_clock::time_point asOf) const
    {
        if (revisitThreshold < std::chrono::system_clock::duration::zero())
        {
            return {
                ForgottenGemsStatus::InvalidThreshold,
                {}
            };
        }

        const std::chrono::system_clock::time_point cutoff =
            asOf - revisitThreshold;
        const std::vector<domain::ListeningEntry> entries =
            listeningCollection_.getAllEntries();
        std::unordered_map<
            std::int64_t,
            std::chrono::system_clock::time_point> mostRecentListenByAlbum;
        mostRecentListenByAlbum.reserve(entries.size());

        for (const domain::ListeningEntry& entry : entries)
        {
            const auto latest = mostRecentListenByAlbum.emplace(
                entry.albumId,
                entry.listenedAt);
            if (!latest.second && entry.listenedAt > latest.first->second)
            {
                latest.first->second = entry.listenedAt;
            }
        }

        std::vector<domain::Album> forgottenAlbums;
        const std::vector<domain::Album> albums =
            musicCollection_.getAllAlbums();

        for (const domain::Album& album : albums)
        {
            const auto latest =
                mostRecentListenByAlbum.find(album.id);
            if (latest != mostRecentListenByAlbum.end()
                && latest->second < cutoff)
            {
                forgottenAlbums.push_back(album);
            }
        }

        return {
            ForgottenGemsStatus::Success,
            std::move(forgottenAlbums)
        };
    }
}
