#pragma once

#include "Album.h"
#include "Genre.h"
#include "MoodTag.h"
#include "Song.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace music::domain
{
    enum class AddAlbumResult
    {
        Added,
        DuplicateId
    };

    enum class AddSongResult
    {
        Added,
        DuplicateId,
        AlbumNotFound
    };

    enum class AddGenreResult
    {
        Added,
        DuplicateId,
        DuplicateName,
        EmptyName
    };

    enum class RenameGenreResult
    {
        Renamed,
        GenreNotFound,
        DuplicateName,
        EmptyName
    };

    enum class AddMoodTagResult
    {
        Added,
        DuplicateId,
        DuplicateName,
        EmptyName
    };

    enum class RenameMoodTagResult
    {
        Renamed,
        MoodTagNotFound,
        DuplicateName,
        EmptyName
    };

    enum class AddGenreToAlbumResult
    {
        Added,
        AlbumNotFound,
        GenreNotFound,
        AlreadyAssociated
    };

    enum class RemoveGenreFromAlbumResult
    {
        Removed,
        AlbumNotFound,
        GenreNotFound,
        NotAssociated
    };

    enum class AddMoodTagToAlbumResult
    {
        Added,
        AlbumNotFound,
        MoodTagNotFound,
        AlreadyAssociated
    };

    enum class RemoveMoodTagFromAlbumResult
    {
        Removed,
        AlbumNotFound,
        MoodTagNotFound,
        NotAssociated
    };

    class MusicCollection
    {
    private:
        std::vector<Album> albums_;
        std::vector<Song> songs_;
        std::vector<Genre> genres_;
        std::vector<MoodTag> moodTags_;

        // Check whether an album ID already exists
        bool hasAlbum(std::int64_t albumId) const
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

        static bool isAsciiWhitespace(char character)
        {
            return character == ' ' || character == '\t' || character == '\n'
                || character == '\r' || character == '\f' || character == '\v';
        }

        static std::string trimLabelName(const std::string& displayName)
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

        static std::string normalizedLabelName(const std::string& displayName)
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

    public:

        // Add a new album to the collection
        AddAlbumResult addAlbum(Album newAlbum)
        {
            // Check for duplicate IDs
            for (std::size_t i = 0; i < albums_.size(); i++)
            {
                if (albums_[i].id == newAlbum.id)
                {
                    return AddAlbumResult::DuplicateId;
                }
            }

            albums_.push_back(newAlbum);
            return AddAlbumResult::Added;
        }

        // Add a new song to the collection
        AddSongResult addSong(Song newSong)
        {
            // Check for duplicate song IDs
            for (std::size_t i = 0; i < songs_.size(); i++)
            {
                if (songs_[i].id == newSong.id)
                {
                    return AddSongResult::DuplicateId;
                }
            }

            // Check whether the referenced album exists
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

        // Find an album using its ID
        std::optional<Album> findAlbum(std::int64_t albumId) const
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

        // Find a song using its ID
        std::optional<Song> findSong(std::int64_t songId) const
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

        // Return a copy of every album in the collection.
        std::vector<Album> getAllAlbums() const
        {
            return albums_;
        }

        // Return a copy of every song in the collection.
        std::vector<Song> getAllSongs() const
        {
            return songs_;
        }

        // Retrieve all songs belonging to an album
        std::optional<std::vector<Song>> songsForAlbum(std::int64_t albumId) const
        {
            // First, verify that the album exists
            if (!hasAlbum(albumId))
            {
                return std::nullopt;
            }

            std::vector<Song> result;

            // Search through the song collection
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

        AddGenreResult addGenre(Genre newGenre)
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

        std::optional<Genre> findGenre(std::int64_t genreId) const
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

        std::vector<Genre> getAllGenres() const
        {
            return genres_;
        }

        RenameGenreResult renameGenre(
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

        AddMoodTagResult addMoodTag(MoodTag newMoodTag)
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

        std::optional<MoodTag> findMoodTag(std::int64_t moodTagId) const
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

        std::vector<MoodTag> getAllMoodTags() const
        {
            return moodTags_;
        }

        RenameMoodTagResult renameMoodTag(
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

        AddGenreToAlbumResult addGenreToAlbum(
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

        RemoveGenreFromAlbumResult removeGenreFromAlbum(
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

        AddMoodTagToAlbumResult addMoodTagToAlbum(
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

        RemoveMoodTagFromAlbumResult removeMoodTagFromAlbum(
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
    };
}