#include "MusicCollection.h"

#include <algorithm>
#include <utility>

namespace music::domain
{
    bool MusicCollection::hasAlbum(std::int64_t albumId) const
    {
        for (std::size_t i = 0; i < albums_.size(); i++)
        {
            if (albums_[i].id == albumId)
            {
                return true;
            }
        }

        return false;
    }

    bool MusicCollection::isAsciiWhitespace(char character)
    {
        return character == ' ' || character == '\t' || character == '\n'
            || character == '\r' || character == '\f' || character == '\v';
    }

    std::string MusicCollection::trimLabelName(const std::string& displayName)
    {
        std::size_t first = 0;
        while (first < displayName.size() && isAsciiWhitespace(displayName[first]))
        {
            ++first;
        }

        std::size_t last = displayName.size();
        while (last > first && isAsciiWhitespace(displayName[last - 1]))
        {
            --last;
        }

        return displayName.substr(first, last - first);
    }

    std::string MusicCollection::normalizedLabelName(const std::string& displayName)
    {
        std::string normalized = trimLabelName(displayName);
        for (char& character : normalized)
        {
            if (character >= 'A' && character <= 'Z')
            {
                character = static_cast<char>(character - 'A' + 'a');
            }
        }

        return normalized;
    }

    AddAlbumResult MusicCollection::addAlbum(Album newAlbum)
    {
        for (std::size_t i = 0; i < albums_.size(); i++)
        {
            if (albums_[i].id == newAlbum.id)
            {
                return AddAlbumResult::DuplicateId;
            }
        }

        for (std::size_t i = 0; i < newAlbum.artistIds.size(); i++)
        {
            for (std::size_t j = 0; j < i; j++)
            {
                if (newAlbum.artistIds[i] == newAlbum.artistIds[j])
                {
                    return AddAlbumResult::DuplicateArtistId;
                }
            }
        }

        for (std::int64_t artistId : newAlbum.artistIds)
        {
            bool artistExists = false;
            for (const Artist& artist : artists_)
            {
                if (artist.id == artistId)
                {
                    artistExists = true;
                    break;
                }
            }

            if (!artistExists)
            {
                return AddAlbumResult::ArtistNotFound;
            }
        }

        for (std::size_t i = 0; i < newAlbum.genreIds.size(); i++)
        {
            for (std::size_t j = 0; j < i; j++)
            {
                if (newAlbum.genreIds[i] == newAlbum.genreIds[j])
                {
                    return AddAlbumResult::DuplicateGenreId;
                }
            }
        }

        for (std::int64_t genreId : newAlbum.genreIds)
        {
            bool genreExists = false;
            for (const Genre& genre : genres_)
            {
                if (genre.id == genreId)
                {
                    genreExists = true;
                    break;
                }
            }

            if (!genreExists)
            {
                return AddAlbumResult::GenreNotFound;
            }
        }

        for (std::size_t i = 0; i < newAlbum.moodTagIds.size(); i++)
        {
            for (std::size_t j = 0; j < i; j++)
            {
                if (newAlbum.moodTagIds[i] == newAlbum.moodTagIds[j])
                {
                    return AddAlbumResult::DuplicateMoodTagId;
                }
            }
        }

        for (std::int64_t moodTagId : newAlbum.moodTagIds)
        {
            bool moodTagExists = false;
            for (const MoodTag& moodTag : moodTags_)
            {
                if (moodTag.id == moodTagId)
                {
                    moodTagExists = true;
                    break;
                }
            }

            if (!moodTagExists)
            {
                return AddAlbumResult::MoodTagNotFound;
            }
        }

        albums_.push_back(newAlbum);
        return AddAlbumResult::Added;
    }

    RemoveAlbumResult MusicCollection::removeAlbum(std::int64_t albumId)
    {
        auto album = std::find_if(
            albums_.begin(),
            albums_.end(),
            [albumId](const Album& existingAlbum)
            {
                return existingAlbum.id == albumId;
            });

        if (album == albums_.end())
        {
            return RemoveAlbumResult::AlbumNotFound;
        }

        albums_.erase(album);
        songs_.erase(
            std::remove_if(
                songs_.begin(),
                songs_.end(),
                [albumId](const Song& song)
                {
                    return song.albumId.has_value()
                        && song.albumId.value() == albumId;
                }),
            songs_.end());

        return RemoveAlbumResult::AlbumRemoved;
    }

    AddSongResult MusicCollection::addSong(Song newSong)
    {
        for (std::size_t i = 0; i < songs_.size(); i++)
        {
            if (songs_[i].id == newSong.id)
            {
                return AddSongResult::DuplicateId;
            }
        }

        if (newSong.albumId.has_value())
        {
            if (!hasAlbum(newSong.albumId.value()))
            {
                return AddSongResult::AlbumNotFound;
            }
        }

        songs_.push_back(newSong);
        return AddSongResult::Added;
    }

    std::optional<Album> MusicCollection::findAlbum(std::int64_t albumId) const
    {
        for (std::size_t i = 0; i < albums_.size(); i++)
        {
            if (albums_[i].id == albumId)
            {
                return albums_[i];
            }
        }

        return std::nullopt;
    }

    std::optional<Song> MusicCollection::findSong(std::int64_t songId) const
    {
        for (std::size_t i = 0; i < songs_.size(); i++)
        {
            if (songs_[i].id == songId)
            {
                return songs_[i];
            }
        }

        return std::nullopt;
    }

    std::vector<Album> MusicCollection::getAllAlbums() const
    {
        return albums_;
    }

    std::vector<Song> MusicCollection::getAllSongs() const
    {
        return songs_;
    }

    std::optional<std::vector<Song>> MusicCollection::songsForAlbum(
        std::int64_t albumId) const
    {
        if (!hasAlbum(albumId))
        {
            return std::nullopt;
        }

        std::vector<Song> result;

        for (std::size_t i = 0; i < songs_.size(); i++)
        {
            if (songs_[i].albumId.has_value())
            {
                if (songs_[i].albumId.value() == albumId)
                {
                    result.push_back(songs_[i]);
                }
            }
        }

        return result;
    }

    AddArtistResult MusicCollection::addArtist(Artist newArtist)
    {
        newArtist.displayName = trimLabelName(newArtist.displayName);
        if (newArtist.displayName.empty())
        {
            return AddArtistResult::EmptyName;
        }

        for (const Artist& artist : artists_)
        {
            if (artist.id == newArtist.id)
            {
                return AddArtistResult::DuplicateId;
            }
        }

        artists_.push_back(std::move(newArtist));
        return AddArtistResult::Added;
    }

    std::optional<Artist> MusicCollection::findArtist(
        std::int64_t artistId) const
    {
        for (const Artist& artist : artists_)
        {
            if (artist.id == artistId)
            {
                return artist;
            }
        }

        return std::nullopt;
    }

    std::vector<Artist> MusicCollection::getAllArtists() const
    {
        return artists_;
    }

    RenameArtistResult MusicCollection::renameArtist(
        std::int64_t artistId,
        std::string newDisplayName)
    {
        for (Artist& artist : artists_)
        {
            if (artist.id == artistId)
            {
                newDisplayName = trimLabelName(newDisplayName);
                if (newDisplayName.empty())
                {
                    return RenameArtistResult::EmptyName;
                }

                artist.displayName = std::move(newDisplayName);
                return RenameArtistResult::Renamed;
            }
        }

        return RenameArtistResult::ArtistNotFound;
    }

    AddArtistToAlbumResult MusicCollection::addArtistToAlbum(
        std::int64_t albumId,
        std::int64_t artistId)
    {
        Album* album = nullptr;
        for (Album& existingAlbum : albums_)
        {
            if (existingAlbum.id == albumId)
            {
                album = &existingAlbum;
                break;
            }
        }

        if (album == nullptr)
        {
            return AddArtistToAlbumResult::AlbumNotFound;
        }

        bool artistExists = false;
        for (const Artist& artist : artists_)
        {
            if (artist.id == artistId)
            {
                artistExists = true;
                break;
            }
        }

        if (!artistExists)
        {
            return AddArtistToAlbumResult::ArtistNotFound;
        }

        for (std::int64_t associatedArtistId : album->artistIds)
        {
            if (associatedArtistId == artistId)
            {
                return AddArtistToAlbumResult::AlreadyAssociated;
            }
        }

        album->artistIds.push_back(artistId);
        return AddArtistToAlbumResult::Added;
    }

    RemoveArtistFromAlbumResult MusicCollection::removeArtistFromAlbum(
        std::int64_t albumId,
        std::int64_t artistId)
    {
        Album* album = nullptr;
        for (Album& existingAlbum : albums_)
        {
            if (existingAlbum.id == albumId)
            {
                album = &existingAlbum;
                break;
            }
        }

        if (album == nullptr)
        {
            return RemoveArtistFromAlbumResult::AlbumNotFound;
        }

        bool artistExists = false;
        for (const Artist& artist : artists_)
        {
            if (artist.id == artistId)
            {
                artistExists = true;
                break;
            }
        }

        if (!artistExists)
        {
            return RemoveArtistFromAlbumResult::ArtistNotFound;
        }

        for (auto association = album->artistIds.begin();
             association != album->artistIds.end();
             ++association)
        {
            if (*association == artistId)
            {
                album->artistIds.erase(association);
                return RemoveArtistFromAlbumResult::Removed;
            }
        }

        return RemoveArtistFromAlbumResult::NotAssociated;
    }

    AddGenreResult MusicCollection::addGenre(Genre newGenre)
    {
        newGenre.displayName = trimLabelName(newGenre.displayName);
        if (newGenre.displayName.empty())
        {
            return AddGenreResult::EmptyName;
        }

        for (const Genre& genre : genres_)
        {
            if (genre.id == newGenre.id)
            {
                return AddGenreResult::DuplicateId;
            }
        }

        const std::string normalizedName = normalizedLabelName(newGenre.displayName);
        for (const Genre& genre : genres_)
        {
            if (normalizedLabelName(genre.displayName) == normalizedName)
            {
                return AddGenreResult::DuplicateName;
            }
        }

        genres_.push_back(std::move(newGenre));
        return AddGenreResult::Added;
    }

    std::optional<Genre> MusicCollection::findGenre(std::int64_t genreId) const
    {
        for (const Genre& genre : genres_)
        {
            if (genre.id == genreId)
            {
                return genre;
            }
        }

        return std::nullopt;
    }

    std::vector<Genre> MusicCollection::getAllGenres() const
    {
        return genres_;
    }

    RenameGenreResult MusicCollection::renameGenre(
        std::int64_t genreId,
        std::string newDisplayName)
    {
        for (Genre& genre : genres_)
        {
            if (genre.id == genreId)
            {
                newDisplayName = trimLabelName(newDisplayName);
                if (newDisplayName.empty())
                {
                    return RenameGenreResult::EmptyName;
                }

                const std::string normalizedName = normalizedLabelName(newDisplayName);
                for (const Genre& otherGenre : genres_)
                {
                    if (otherGenre.id != genreId
                        && normalizedLabelName(otherGenre.displayName) == normalizedName)
                    {
                        return RenameGenreResult::DuplicateName;
                    }
                }

                genre.displayName = std::move(newDisplayName);
                return RenameGenreResult::Renamed;
            }
        }

        return RenameGenreResult::GenreNotFound;
    }

    RemoveGenreResult MusicCollection::removeGenre(std::int64_t genreId)
    {
        auto genre = std::find_if(
            genres_.begin(),
            genres_.end(),
            [genreId](const Genre& existingGenre)
            {
                return existingGenre.id == genreId;
            });

        if (genre == genres_.end())
        {
            return RemoveGenreResult::GenreNotFound;
        }

        genres_.erase(genre);
        for (Album& album : albums_)
        {
            album.genreIds.erase(
                std::remove(
                    album.genreIds.begin(),
                    album.genreIds.end(),
                    genreId),
                album.genreIds.end());
        }

        return RemoveGenreResult::GenreRemoved;
    }

    AddMoodTagResult MusicCollection::addMoodTag(MoodTag newMoodTag)
    {
        newMoodTag.displayName = trimLabelName(newMoodTag.displayName);
        if (newMoodTag.displayName.empty())
        {
            return AddMoodTagResult::EmptyName;
        }

        for (const MoodTag& moodTag : moodTags_)
        {
            if (moodTag.id == newMoodTag.id)
            {
                return AddMoodTagResult::DuplicateId;
            }
        }

        const std::string normalizedName =
            normalizedLabelName(newMoodTag.displayName);
        for (const MoodTag& moodTag : moodTags_)
        {
            if (normalizedLabelName(moodTag.displayName) == normalizedName)
            {
                return AddMoodTagResult::DuplicateName;
            }
        }

        moodTags_.push_back(std::move(newMoodTag));
        return AddMoodTagResult::Added;
    }

    std::optional<MoodTag> MusicCollection::findMoodTag(
        std::int64_t moodTagId) const
    {
        for (const MoodTag& moodTag : moodTags_)
        {
            if (moodTag.id == moodTagId)
            {
                return moodTag;
            }
        }

        return std::nullopt;
    }

    std::vector<MoodTag> MusicCollection::getAllMoodTags() const
    {
        return moodTags_;
    }

    RenameMoodTagResult MusicCollection::renameMoodTag(
        std::int64_t moodTagId,
        std::string newDisplayName)
    {
        for (MoodTag& moodTag : moodTags_)
        {
            if (moodTag.id == moodTagId)
            {
                newDisplayName = trimLabelName(newDisplayName);
                if (newDisplayName.empty())
                {
                    return RenameMoodTagResult::EmptyName;
                }

                const std::string normalizedName =
                    normalizedLabelName(newDisplayName);
                for (const MoodTag& otherMoodTag : moodTags_)
                {
                    if (otherMoodTag.id != moodTagId
                        && normalizedLabelName(otherMoodTag.displayName)
                            == normalizedName)
                    {
                        return RenameMoodTagResult::DuplicateName;
                    }
                }

                moodTag.displayName = std::move(newDisplayName);
                return RenameMoodTagResult::Renamed;
            }
        }

        return RenameMoodTagResult::MoodTagNotFound;
    }

    RemoveMoodTagResult MusicCollection::removeMoodTag(
        std::int64_t moodTagId)
    {
        auto moodTag = std::find_if(
            moodTags_.begin(),
            moodTags_.end(),
            [moodTagId](const MoodTag& existingMoodTag)
            {
                return existingMoodTag.id == moodTagId;
            });

        if (moodTag == moodTags_.end())
        {
            return RemoveMoodTagResult::MoodTagNotFound;
        }

        moodTags_.erase(moodTag);
        for (Album& album : albums_)
        {
            album.moodTagIds.erase(
                std::remove(
                    album.moodTagIds.begin(),
                    album.moodTagIds.end(),
                    moodTagId),
                album.moodTagIds.end());
        }

        return RemoveMoodTagResult::MoodTagRemoved;
    }

    AddGenreToAlbumResult MusicCollection::addGenreToAlbum(
        std::int64_t albumId,
        std::int64_t genreId)
    {
        Album* album = nullptr;
        for (Album& existingAlbum : albums_)
        {
            if (existingAlbum.id == albumId)
            {
                album = &existingAlbum;
                break;
            }
        }

        if (album == nullptr)
        {
            return AddGenreToAlbumResult::AlbumNotFound;
        }

        bool genreExists = false;
        for (const Genre& genre : genres_)
        {
            if (genre.id == genreId)
            {
                genreExists = true;
                break;
            }
        }

        if (!genreExists)
        {
            return AddGenreToAlbumResult::GenreNotFound;
        }

        for (std::int64_t associatedGenreId : album->genreIds)
        {
            if (associatedGenreId == genreId)
            {
                return AddGenreToAlbumResult::AlreadyAssociated;
            }
        }

        album->genreIds.push_back(genreId);
        return AddGenreToAlbumResult::Added;
    }

    RemoveGenreFromAlbumResult MusicCollection::removeGenreFromAlbum(
        std::int64_t albumId,
        std::int64_t genreId)
    {
        Album* album = nullptr;
        for (Album& existingAlbum : albums_)
        {
            if (existingAlbum.id == albumId)
            {
                album = &existingAlbum;
                break;
            }
        }

        if (album == nullptr)
        {
            return RemoveGenreFromAlbumResult::AlbumNotFound;
        }

        bool genreExists = false;
        for (const Genre& genre : genres_)
        {
            if (genre.id == genreId)
            {
                genreExists = true;
                break;
            }
        }

        if (!genreExists)
        {
            return RemoveGenreFromAlbumResult::GenreNotFound;
        }

        for (auto association = album->genreIds.begin();
             association != album->genreIds.end();
             ++association)
        {
            if (*association == genreId)
            {
                album->genreIds.erase(association);
                return RemoveGenreFromAlbumResult::Removed;
            }
        }

        return RemoveGenreFromAlbumResult::NotAssociated;
    }

    AddMoodTagToAlbumResult MusicCollection::addMoodTagToAlbum(
        std::int64_t albumId,
        std::int64_t moodTagId)
    {
        Album* album = nullptr;
        for (Album& existingAlbum : albums_)
        {
            if (existingAlbum.id == albumId)
            {
                album = &existingAlbum;
                break;
            }
        }

        if (album == nullptr)
        {
            return AddMoodTagToAlbumResult::AlbumNotFound;
        }

        bool moodTagExists = false;
        for (const MoodTag& moodTag : moodTags_)
        {
            if (moodTag.id == moodTagId)
            {
                moodTagExists = true;
                break;
            }
        }

        if (!moodTagExists)
        {
            return AddMoodTagToAlbumResult::MoodTagNotFound;
        }

        for (std::int64_t associatedMoodTagId : album->moodTagIds)
        {
            if (associatedMoodTagId == moodTagId)
            {
                return AddMoodTagToAlbumResult::AlreadyAssociated;
            }
        }

        album->moodTagIds.push_back(moodTagId);
        return AddMoodTagToAlbumResult::Added;
    }

    RemoveMoodTagFromAlbumResult MusicCollection::removeMoodTagFromAlbum(
        std::int64_t albumId,
        std::int64_t moodTagId)
    {
        Album* album = nullptr;
        for (Album& existingAlbum : albums_)
        {
            if (existingAlbum.id == albumId)
            {
                album = &existingAlbum;
                break;
            }
        }

        if (album == nullptr)
        {
            return RemoveMoodTagFromAlbumResult::AlbumNotFound;
        }

        bool moodTagExists = false;
        for (const MoodTag& moodTag : moodTags_)
        {
            if (moodTag.id == moodTagId)
            {
                moodTagExists = true;
                break;
            }
        }

        if (!moodTagExists)
        {
            return RemoveMoodTagFromAlbumResult::MoodTagNotFound;
        }

        for (auto association = album->moodTagIds.begin();
             association != album->moodTagIds.end();
             ++association)
        {
            if (*association == moodTagId)
            {
                album->moodTagIds.erase(association);
                return RemoveMoodTagFromAlbumResult::Removed;
            }
        }

        return RemoveMoodTagFromAlbumResult::NotAssociated;
    }
}
