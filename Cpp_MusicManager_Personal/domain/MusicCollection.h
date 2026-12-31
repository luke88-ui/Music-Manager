#pragma once

#include "Album.h"
#include "Artist.h"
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
        DuplicateId,
        DuplicateArtistId,
        ArtistNotFound,
        DuplicateGenreId,
        GenreNotFound,
        DuplicateMoodTagId,
        MoodTagNotFound,
        EmptyTitle,
        InvalidReleaseYear
    };

    enum class RemoveAlbumResult
    {
        AlbumRemoved,
        AlbumNotFound
    };

    enum class AddSongResult
    {
        Added,
        DuplicateId,
        AlbumNotFound
    };

    enum class AddArtistResult
    {
        Added,
        DuplicateId,
        EmptyName
    };

    enum class RenameArtistResult
    {
        Renamed,
        ArtistNotFound,
        EmptyName
    };

    enum class AddArtistToAlbumResult
    {
        Added,
        AlbumNotFound,
        ArtistNotFound,
        AlreadyAssociated
    };

    enum class RemoveArtistFromAlbumResult
    {
        Removed,
        AlbumNotFound,
        ArtistNotFound,
        NotAssociated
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

    enum class RemoveGenreResult
    {
        GenreRemoved,
        GenreNotFound
    };

    enum class AddMoodTagResult
    {
        Added,
        DuplicateId,
        DuplicateName,
        EmptyName
    };

    enum class AddAlbumBatchStatus
    {
        Added,
        ArtistRejected,
        GenreRejected,
        MoodTagRejected,
        AlbumRejected
    };

    struct AddAlbumBatchResult
    {
        AddAlbumBatchStatus status;
        std::optional<AddArtistResult> artistResult;
        std::optional<AddGenreResult> genreResult;
        std::optional<AddMoodTagResult> moodTagResult;
        std::optional<AddAlbumResult> albumResult;
    };

    enum class RenameMoodTagResult
    {
        Renamed,
        MoodTagNotFound,
        DuplicateName,
        EmptyName
    };

    enum class RemoveMoodTagResult
    {
        MoodTagRemoved,
        MoodTagNotFound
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
        std::vector<Artist> artists_;
        std::vector<Genre> genres_;
        std::vector<MoodTag> moodTags_;

        // Check whether an album ID already exists
        bool hasAlbum(std::int64_t albumId) const;
        static bool isAsciiWhitespace(char character);
        static std::string trimAsciiWhitespace(const std::string& value);
        static std::string normalizedLabelName(const std::string& displayName);
        void swap(MusicCollection& other) noexcept;

    public:

        // Add a new album to the collection
        AddAlbumResult addAlbum(Album newAlbum);
        AddAlbumBatchResult addAlbumWithEntities(
            Album album,
            std::vector<Artist> newArtists,
            std::vector<Genre> newGenres,
            std::vector<MoodTag> newMoodTags);
        RemoveAlbumResult removeAlbum(std::int64_t albumId);

        // Add a new song to the collection
        AddSongResult addSong(Song newSong);

        // Find an album using its ID
        std::optional<Album> findAlbum(std::int64_t albumId) const;

        // Find a song using its ID
        std::optional<Song> findSong(std::int64_t songId) const;

        // Return a copy of every album in the collection.
        std::vector<Album> getAllAlbums() const;

        // Return a copy of every song in the collection.
        std::vector<Song> getAllSongs() const;

        // Retrieve all songs belonging to an album
        std::optional<std::vector<Song>> songsForAlbum(std::int64_t albumId) const;

        AddArtistResult addArtist(Artist newArtist);
        std::optional<Artist> findArtist(std::int64_t artistId) const;
        std::vector<Artist> getAllArtists() const;
        RenameArtistResult renameArtist(
            std::int64_t artistId,
            std::string newDisplayName);
        AddArtistToAlbumResult addArtistToAlbum(
            std::int64_t albumId,
            std::int64_t artistId);
        RemoveArtistFromAlbumResult removeArtistFromAlbum(
            std::int64_t albumId,
            std::int64_t artistId);

        AddGenreResult addGenre(Genre newGenre);
        std::optional<Genre> findGenre(std::int64_t genreId) const;
        std::vector<Genre> getAllGenres() const;
        RenameGenreResult renameGenre(
            std::int64_t genreId,
            std::string newDisplayName);
        RemoveGenreResult removeGenre(std::int64_t genreId);

        AddMoodTagResult addMoodTag(MoodTag newMoodTag);
        std::optional<MoodTag> findMoodTag(std::int64_t moodTagId) const;
        std::vector<MoodTag> getAllMoodTags() const;
        RenameMoodTagResult renameMoodTag(
            std::int64_t moodTagId,
            std::string newDisplayName);
        RemoveMoodTagResult removeMoodTag(std::int64_t moodTagId);

        AddGenreToAlbumResult addGenreToAlbum(
            std::int64_t albumId,
            std::int64_t genreId);

        RemoveGenreFromAlbumResult removeGenreFromAlbum(
            std::int64_t albumId,
            std::int64_t genreId);

        AddMoodTagToAlbumResult addMoodTagToAlbum(
            std::int64_t albumId,
            std::int64_t moodTagId);

        RemoveMoodTagFromAlbumResult removeMoodTagFromAlbum(
            std::int64_t albumId,
            std::int64_t moodTagId);
    };
}