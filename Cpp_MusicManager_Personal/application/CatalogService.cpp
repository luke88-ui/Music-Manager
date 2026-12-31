#include "CatalogService.h"

#include <utility>

namespace music::application
{
    CatalogService::CatalogService(
        domain::MusicCollection& collection,
        IdAllocator& idAllocator)
        : collection_(collection),
          idAllocator_(idAllocator)
    {
    }

    domain::AddAlbumResult CatalogService::addAlbum(domain::Album album)
    {
        const domain::AddAlbumResult result = collection_.addAlbum(album);
        if (result == domain::AddAlbumResult::Added)
        {
            idAllocator_.observeExisting(EntityIdType::Album, album.id);
        }

        return result;
    }

    AlbumCreationResult CatalogService::createAlbum(
        std::string title,
        std::vector<std::int64_t> artistIds,
        std::optional<int> releaseYear,
        std::vector<std::int64_t> genreIds,
        std::vector<std::int64_t> moodTagIds)
    {
        const auto id = idAllocator_.nextId(EntityIdType::Album);
        if (!id.has_value())
        {
            return {
                CatalogCreationStatus::IdExhausted,
                std::nullopt,
                std::nullopt};
        }

        domain::Album album(
            id.value(),
            std::move(title),
            std::move(artistIds),
            releaseYear);
        album.genreIds = std::move(genreIds);
        album.moodTagIds = std::move(moodTagIds);

        const domain::AddAlbumResult result =
            collection_.addAlbum(std::move(album));
        if (result != domain::AddAlbumResult::Added)
        {
            return {
                CatalogCreationStatus::DomainRejected,
                std::nullopt,
                result};
        }

        return {CatalogCreationStatus::Created, id, result};
    }

    AlbumBatchCreationResult CatalogService::createAlbumWithNewEntities(
        AlbumCreationRequest request)
    {
        std::vector<std::int64_t> newArtistIds;
        newArtistIds.reserve(request.newArtistNames.size());
        for (std::size_t index = 0;
             index < request.newArtistNames.size();
             ++index)
        {
            const auto id = idAllocator_.nextId(EntityIdType::Artist);
            if (!id.has_value())
            {
                return {
                    CatalogCreationStatus::IdExhausted,
                    std::nullopt,
                    EntityIdType::Artist,
                    std::nullopt};
            }

            newArtistIds.push_back(id.value());
        }

        std::vector<std::int64_t> newGenreIds;
        newGenreIds.reserve(request.newGenreNames.size());
        for (std::size_t index = 0;
             index < request.newGenreNames.size();
             ++index)
        {
            const auto id = idAllocator_.nextId(EntityIdType::Genre);
            if (!id.has_value())
            {
                return {
                    CatalogCreationStatus::IdExhausted,
                    std::nullopt,
                    EntityIdType::Genre,
                    std::nullopt};
            }

            newGenreIds.push_back(id.value());
        }

        std::vector<std::int64_t> newMoodTagIds;
        newMoodTagIds.reserve(request.newMoodTagNames.size());
        for (std::size_t index = 0;
             index < request.newMoodTagNames.size();
             ++index)
        {
            const auto id = idAllocator_.nextId(EntityIdType::MoodTag);
            if (!id.has_value())
            {
                return {
                    CatalogCreationStatus::IdExhausted,
                    std::nullopt,
                    EntityIdType::MoodTag,
                    std::nullopt};
            }

            newMoodTagIds.push_back(id.value());
        }

        const auto albumId = idAllocator_.nextId(EntityIdType::Album);
        if (!albumId.has_value())
        {
            return {
                CatalogCreationStatus::IdExhausted,
                std::nullopt,
                EntityIdType::Album,
                std::nullopt};
        }

        std::vector<domain::Artist> newArtists;
        newArtists.reserve(request.newArtistNames.size());
        for (std::size_t index = 0;
             index < request.newArtistNames.size();
             ++index)
        {
            newArtists.emplace_back(
                newArtistIds[index],
                std::move(request.newArtistNames[index]));
        }

        std::vector<domain::Genre> newGenres;
        newGenres.reserve(request.newGenreNames.size());
        for (std::size_t index = 0;
             index < request.newGenreNames.size();
             ++index)
        {
            newGenres.emplace_back(
                newGenreIds[index],
                std::move(request.newGenreNames[index]));
        }

        std::vector<domain::MoodTag> newMoodTags;
        newMoodTags.reserve(request.newMoodTagNames.size());
        for (std::size_t index = 0;
             index < request.newMoodTagNames.size();
             ++index)
        {
            newMoodTags.emplace_back(
                newMoodTagIds[index],
                std::move(request.newMoodTagNames[index]));
        }

        request.artistIds.insert(
            request.artistIds.end(),
            newArtistIds.begin(),
            newArtistIds.end());
        request.genreIds.insert(
            request.genreIds.end(),
            newGenreIds.begin(),
            newGenreIds.end());
        request.moodTagIds.insert(
            request.moodTagIds.end(),
            newMoodTagIds.begin(),
            newMoodTagIds.end());

        domain::Album album(
            albumId.value(),
            std::move(request.title),
            std::move(request.artistIds),
            request.releaseYear);
        album.genreIds = std::move(request.genreIds);
        album.moodTagIds = std::move(request.moodTagIds);

        const domain::AddAlbumBatchResult result =
            collection_.addAlbumWithEntities(
                std::move(album),
                std::move(newArtists),
                std::move(newGenres),
                std::move(newMoodTags));
        if (result.status != domain::AddAlbumBatchStatus::Added)
        {
            return {
                CatalogCreationStatus::DomainRejected,
                std::nullopt,
                std::nullopt,
                result};
        }

        return {
            CatalogCreationStatus::Created,
            albumId,
            std::nullopt,
            result};
    }

    ArtistCreationResult CatalogService::createArtist(std::string displayName)
    {
        const auto id = idAllocator_.nextId(EntityIdType::Artist);
        if (!id.has_value())
        {
            return {
                CatalogCreationStatus::IdExhausted,
                std::nullopt,
                std::nullopt};
        }

        const domain::AddArtistResult result =
            collection_.addArtist(domain::Artist(id.value(), std::move(displayName)));
        if (result != domain::AddArtistResult::Added)
        {
            return {
                CatalogCreationStatus::DomainRejected,
                std::nullopt,
                result};
        }

        return {CatalogCreationStatus::Created, id, result};
    }

    GenreCreationResult CatalogService::createGenre(std::string displayName)
    {
        const auto id = idAllocator_.nextId(EntityIdType::Genre);
        if (!id.has_value())
        {
            return {
                CatalogCreationStatus::IdExhausted,
                std::nullopt,
                std::nullopt};
        }

        const domain::AddGenreResult result =
            collection_.addGenre(domain::Genre(id.value(), std::move(displayName)));
        if (result != domain::AddGenreResult::Added)
        {
            return {
                CatalogCreationStatus::DomainRejected,
                std::nullopt,
                result};
        }

        return {CatalogCreationStatus::Created, id, result};
    }

    MoodTagCreationResult CatalogService::createMoodTag(
        std::string displayName)
    {
        const auto id = idAllocator_.nextId(EntityIdType::MoodTag);
        if (!id.has_value())
        {
            return {
                CatalogCreationStatus::IdExhausted,
                std::nullopt,
                std::nullopt};
        }

        const domain::AddMoodTagResult result = collection_.addMoodTag(
            domain::MoodTag(id.value(), std::move(displayName)));
        if (result != domain::AddMoodTagResult::Added)
        {
            return {
                CatalogCreationStatus::DomainRejected,
                std::nullopt,
                result};
        }

        return {CatalogCreationStatus::Created, id, result};
    }

    SongCreationResult CatalogService::createSong(
        std::string trackTitle,
        std::optional<int> trackNumber,
        std::optional<std::int64_t> albumId)
    {
        const auto id = idAllocator_.nextId(EntityIdType::Song);
        if (!id.has_value())
        {
            return {
                CatalogCreationStatus::IdExhausted,
                std::nullopt,
                std::nullopt};
        }

        const domain::AddSongResult result = collection_.addSong(domain::Song(
            id.value(),
            std::move(trackTitle),
            trackNumber,
            albumId));
        if (result != domain::AddSongResult::Added)
        {
            return {
                CatalogCreationStatus::DomainRejected,
                std::nullopt,
                result};
        }

        return {CatalogCreationStatus::Created, id, result};
    }

    std::optional<domain::Album> CatalogService::findAlbum(
        std::int64_t albumId) const
    {
        return collection_.findAlbum(albumId);
    }

    std::vector<domain::Album> CatalogService::getAllAlbums() const
    {
        return collection_.getAllAlbums();
    }

    std::vector<AlbumSummary> CatalogService::getAlbumSummaries() const
    {
        const std::vector<domain::Album> albums = collection_.getAllAlbums();
        std::vector<AlbumSummary> summaries;
        summaries.reserve(albums.size());

        for (const domain::Album& album : albums)
        {
            AlbumSummary summary{
                album.id,
                album.title,
                album.releaseYear,
                {},
                {}};

            for (std::int64_t artistId : album.artistIds)
            {
                const auto artist = collection_.findArtist(artistId);
                if (artist.has_value())
                {
                    summary.artistNames.push_back(artist->displayName);
                }
            }

            for (std::int64_t genreId : album.genreIds)
            {
                const auto genre = collection_.findGenre(genreId);
                if (genre.has_value())
                {
                    summary.genreNames.push_back(genre->displayName);
                }
            }

            summaries.push_back(std::move(summary));
        }

        return summaries;
    }

    std::vector<CatalogEntityOption> CatalogService::getArtistOptions() const
    {
        const std::vector<domain::Artist> artists = collection_.getAllArtists();
        std::vector<CatalogEntityOption> options;
        options.reserve(artists.size());

        for (const domain::Artist& artist : artists)
        {
            options.push_back({artist.id, artist.displayName});
        }

        return options;
    }

    std::vector<CatalogEntityOption> CatalogService::getGenreOptions() const
    {
        const std::vector<domain::Genre> genres = collection_.getAllGenres();
        std::vector<CatalogEntityOption> options;
        options.reserve(genres.size());

        for (const domain::Genre& genre : genres)
        {
            options.push_back({genre.id, genre.displayName});
        }

        return options;
    }

    std::vector<CatalogEntityOption> CatalogService::getMoodTagOptions() const
    {
        const std::vector<domain::MoodTag> moodTags =
            collection_.getAllMoodTags();
        std::vector<CatalogEntityOption> options;
        options.reserve(moodTags.size());

        for (const domain::MoodTag& moodTag : moodTags)
        {
            options.push_back({moodTag.id, moodTag.displayName});
        }

        return options;
    }

    std::optional<AlbumDetails> CatalogService::getAlbumDetails(
        std::int64_t albumId) const
    {
        const auto album = findAlbum(albumId);
        if (!album.has_value())
        {
            return std::nullopt;
        }

        AlbumDetails details{
            album->id,
            album->title,
            album->releaseYear,
            {},
            {},
            {}};

        for (std::int64_t artistId : album->artistIds)
        {
            const auto artist = collection_.findArtist(artistId);
            if (artist.has_value())
            {
                details.artistNames.push_back(artist->displayName);
            }
        }

        for (std::int64_t genreId : album->genreIds)
        {
            const auto genre = collection_.findGenre(genreId);
            if (genre.has_value())
            {
                details.genreNames.push_back(genre->displayName);
            }
        }

        for (std::int64_t moodTagId : album->moodTagIds)
        {
            const auto moodTag = collection_.findMoodTag(moodTagId);
            if (moodTag.has_value())
            {
                details.moodTagNames.push_back(moodTag->displayName);
            }
        }

        return details;
    }

    domain::RemoveAlbumResult CatalogService::removeAlbum(
        std::int64_t albumId)
    {
        return collection_.removeAlbum(albumId);
    }
}
