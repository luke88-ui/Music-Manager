#pragma once

#include "Album.h"
#include "Song.h"

#include <cstdint>
#include <optional>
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

    class MusicCollection
    {
    private:
        std::vector<Album> albums_;
        std::vector<Song> songs_;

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
    };
}