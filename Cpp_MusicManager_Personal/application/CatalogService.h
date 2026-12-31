#pragma once

#include "IdAllocator.h"
#include "domain/MusicCollection.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace music::application
{
    struct AlbumSummary
    {
        std::int64_t id;
        std::string title;
        std::optional<int> releaseYear;
        std::vector<std::string> artistNames;
        std::vector<std::string> genreNames;
    };

    struct AlbumDetails
    {
        std::int64_t id;
        std::string title;
        std::optional<int> releaseYear;
        std::vector<std::string> artistNames;
        std::vector<std::string> genreNames;
        std::vector<std::string> moodTagNames;
    };

    struct CatalogEntityOption
    {
        std::int64_t id;
        std::string displayName;
    };

    struct AlbumCreationRequest
    {
        std::string title;
        std::optional<int> releaseYear;
        std::vector<std::int64_t> artistIds;
        std::vector<std::int64_t> genreIds;
        std::vector<std::int64_t> moodTagIds;
        std::vector<std::string> newArtistNames;
        std::vector<std::string> newGenreNames;
        std::vector<std::string> newMoodTagNames;
    };

    enum class CatalogCreationStatus
    {
        Created,
        IdExhausted,
        DomainRejected
    };

    struct AlbumCreationResult
    {
        CatalogCreationStatus status;
        std::optional<std::int64_t> id;
        std::optional<domain::AddAlbumResult> domainResult;
    };

    struct AlbumBatchCreationResult
    {
        CatalogCreationStatus status;
        std::optional<std::int64_t> id;
        std::optional<EntityIdType> exhaustedEntityType;
        std::optional<domain::AddAlbumBatchResult> domainResult;
    };

    struct ArtistCreationResult
    {
        CatalogCreationStatus status;
        std::optional<std::int64_t> id;
        std::optional<domain::AddArtistResult> domainResult;
    };

    struct GenreCreationResult
    {
        CatalogCreationStatus status;
        std::optional<std::int64_t> id;
        std::optional<domain::AddGenreResult> domainResult;
    };

    struct MoodTagCreationResult
    {
        CatalogCreationStatus status;
        std::optional<std::int64_t> id;
        std::optional<domain::AddMoodTagResult> domainResult;
    };

    struct SongCreationResult
    {
        CatalogCreationStatus status;
        std::optional<std::int64_t> id;
        std::optional<domain::AddSongResult> domainResult;
    };

    class CatalogService
    {
    public:
        CatalogService(
            domain::MusicCollection& collection,
            IdAllocator& idAllocator);

        domain::AddAlbumResult addAlbum(domain::Album album);
        AlbumCreationResult createAlbum(
            std::string title,
            std::vector<std::int64_t> artistIds = {},
            std::optional<int> releaseYear = std::nullopt,
            std::vector<std::int64_t> genreIds = {},
            std::vector<std::int64_t> moodTagIds = {});
        AlbumBatchCreationResult createAlbumWithNewEntities(
            AlbumCreationRequest request);
        ArtistCreationResult createArtist(std::string displayName);
        GenreCreationResult createGenre(std::string displayName);
        MoodTagCreationResult createMoodTag(std::string displayName);
        SongCreationResult createSong(
            std::string trackTitle,
            std::optional<int> trackNumber = std::nullopt,
            std::optional<std::int64_t> albumId = std::nullopt);
        std::optional<domain::Album> findAlbum(std::int64_t albumId) const;
        std::vector<domain::Album> getAllAlbums() const;
        std::vector<AlbumSummary> getAlbumSummaries() const;
        std::vector<CatalogEntityOption> getArtistOptions() const;
        std::vector<CatalogEntityOption> getGenreOptions() const;
        std::vector<CatalogEntityOption> getMoodTagOptions() const;
        std::optional<AlbumDetails> getAlbumDetails(
            std::int64_t albumId) const;
        domain::RemoveAlbumResult removeAlbum(std::int64_t albumId);

    private:
        domain::MusicCollection& collection_;
        IdAllocator& idAllocator_;
    };
}
