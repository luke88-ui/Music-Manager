#include "domain/MusicCollection.h"

#include <cstdint>
#include <iostream>
#include <string>

namespace
{
	int failures = 0;

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			std::cerr << __FILE__ << ':' << __LINE__ \
				<< ": CHECK failed: " #condition << '\n'; \
			++failures; \
		} \
	} while (false)

	void testAddAndFindAlbum()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(7, "Artist"))
			== music::domain::AddArtistResult::Added);
		const music::domain::Album album(10, "Album", {7}, 2020);

		CHECK(collection.addAlbum(album) == music::domain::AddAlbumResult::Added);

		const auto found = collection.findAlbum(10);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->title == "Album");
			CHECK(found->artistIds.size() == 1);
			if (found->artistIds.size() == 1)
			{
				CHECK(found->artistIds[0] == 7);
			}
			CHECK(found->releaseYear == 2020);
		}
		CHECK(!collection.findAlbum(999).has_value());
	}

	void testRejectDuplicateAlbumId()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(1, "Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Other Artist"))
			== music::domain::AddArtistResult::Added);

		CHECK(collection.addAlbum(music::domain::Album(10, "Original", {1}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(10, "Replacement", {2}))
			== music::domain::AddAlbumResult::DuplicateId);

		const auto found = collection.findAlbum(10);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->title == "Original");
			CHECK(found->artistIds.size() == 1);
			if (found->artistIds.size() == 1)
			{
				CHECK(found->artistIds[0] == 1);
			}
		}
	}

	void testDuplicateAlbumTitlesAreAllowed()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Shared Title", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(20, "Shared Title", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(
			music::domain::Album(30, " \tShared Title\n ", {}))
			== music::domain::AddAlbumResult::Added);

		const auto first = collection.findAlbum(10);
		const auto second = collection.findAlbum(20);
		const auto third = collection.findAlbum(30);
		CHECK(first.has_value());
		CHECK(second.has_value());
		CHECK(third.has_value());
		if (first.has_value())
		{
			CHECK(first->id == 10);
			CHECK(first->title == "Shared Title");
		}
		if (second.has_value())
		{
			CHECK(second->id == 20);
			CHECK(second->title == "Shared Title");
		}
		if (third.has_value())
		{
			CHECK(third->id == 30);
			CHECK(third->title == "Shared Title");
		}
		CHECK(collection.getAllAlbums().size() == 3);
	}

	void testRejectEmptyAlbumTitle()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addAlbum(music::domain::Album(10, "", {}))
			== music::domain::AddAlbumResult::EmptyTitle);
		CHECK(collection.getAllAlbums().empty());
		CHECK(!collection.findAlbum(10).has_value());
	}

	void testRejectWhitespaceOnlyAlbumTitles()
	{
		music::domain::MusicCollection collection;
		const std::string whitespaceCharacters = " \t\n\r\f\v";
		std::int64_t albumId = 10;

		for (char whitespace : whitespaceCharacters)
		{
			CHECK(collection.addAlbum(music::domain::Album(
				albumId++,
				std::string(1, whitespace),
				{}))
				== music::domain::AddAlbumResult::EmptyTitle);
		}

		CHECK(collection.getAllAlbums().empty());
	}

	void testAlbumTitleTrimmingPreservesInternalContent()
	{
		music::domain::MusicCollection collection;
		const std::string originalTitle =
			" \t\n\r\f\vKind \t  of Blue\v\f\r\n\t ";
		const music::domain::Album album(10, originalTitle, {});

		CHECK(collection.addAlbum(album)
			== music::domain::AddAlbumResult::Added);
		CHECK(album.title == originalTitle);

		const auto stored = collection.findAlbum(10);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->title == "Kind \t  of Blue");
		}
	}

	void testAlbumReleaseYearValidation()
	{
		const auto checkAccepted = [](std::optional<int> releaseYear)
		{
			music::domain::MusicCollection collection;
			CHECK(collection.addAlbum(music::domain::Album(
				10,
				"Valid Year",
				{},
				releaseYear))
				== music::domain::AddAlbumResult::Added);

			const auto stored = collection.findAlbum(10);
			CHECK(stored.has_value());
			if (stored.has_value())
			{
				CHECK(stored->releaseYear == releaseYear);
			}
		};

		checkAccepted(std::nullopt);
		checkAccepted(1);
		checkAccepted(9999);

		const auto checkRejected = [](int releaseYear)
		{
			music::domain::MusicCollection collection;
			CHECK(collection.addAlbum(music::domain::Album(
				1,
				"Existing Album",
				{},
				std::nullopt))
				== music::domain::AddAlbumResult::Added);

			CHECK(collection.addAlbum(music::domain::Album(
				2,
				"Invalid Year",
				{},
				releaseYear))
				== music::domain::AddAlbumResult::InvalidReleaseYear);
			CHECK(collection.getAllAlbums().size() == 1);
			CHECK(!collection.findAlbum(2).has_value());

			const auto unchanged = collection.findAlbum(1);
			CHECK(unchanged.has_value());
			if (unchanged.has_value())
			{
				CHECK(unchanged->title == "Existing Album");
				CHECK(!unchanged->releaseYear.has_value());
			}
		};

		checkRejected(0);
		checkRejected(-1);
		checkRejected(10000);
	}

	void testDuplicateAlbumIdPrecedesEmptyTitleValidation()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(
			music::domain::Album(10, "Existing Album", {}))
			== music::domain::AddAlbumResult::Added);

		CHECK(collection.addAlbum(music::domain::Album(10, " \t\r\n ", {}))
			== music::domain::AddAlbumResult::DuplicateId);

		const auto stored = collection.findAlbum(10);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->title == "Existing Album");
		}
		CHECK(collection.getAllAlbums().size() == 1);
	}

	void testRejectAlbumWithDuplicateArtistIds()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(1, "First Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Second Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(10, "Existing", {1, 2}))
			== music::domain::AddAlbumResult::Added);

		CHECK(collection.addAlbum(music::domain::Album(20, "Duplicate", {1, 1}))
			== music::domain::AddAlbumResult::DuplicateArtistId);

		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(!collection.findAlbum(20).has_value());
		const auto existing = collection.findAlbum(10);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->title == "Existing");
			CHECK(existing->artistIds.size() == 2);
			if (existing->artistIds.size() == 2)
			{
				CHECK(existing->artistIds[0] == 1);
				CHECK(existing->artistIds[1] == 2);
			}
		}
	}

	void testRejectAlbumWithUnknownArtistId()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(1, "Known Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(10, "Existing", {1}))
			== music::domain::AddAlbumResult::Added);

		CHECK(collection.addAlbum(music::domain::Album(20, "Unknown Artist", {1, 999}))
			== music::domain::AddAlbumResult::ArtistNotFound);

		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(!collection.findAlbum(20).has_value());
		const auto existing = collection.findAlbum(10);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->title == "Existing");
			CHECK(existing->artistIds.size() == 1);
			if (existing->artistIds.size() == 1)
			{
				CHECK(existing->artistIds[0] == 1);
			}
		}
	}

	void testAddAlbumWithMultipleValidArtists()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(1, "First Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Second Artist"))
			== music::domain::AddArtistResult::Added);

		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {1, 2}))
			== music::domain::AddAlbumResult::Added);

		const auto album = collection.findAlbum(10);
		CHECK(album.has_value());
		if (album.has_value())
		{
			CHECK(album->artistIds.size() == 2);
			if (album->artistIds.size() == 2)
			{
				CHECK(album->artistIds[0] == 1);
				CHECK(album->artistIds[1] == 2);
			}
		}
	}

	void testAddAlbumWithMultipleValidGenres()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(2, "Bebop"))
			== music::domain::AddGenreResult::Added);

		music::domain::Album album(10, "Album", {});
		album.genreIds = {1, 2};
		CHECK(collection.addAlbum(album) == music::domain::AddAlbumResult::Added);

		const auto stored = collection.findAlbum(10);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->genreIds.size() == 2);
			if (stored->genreIds.size() == 2)
			{
				CHECK(stored->genreIds[0] == 1);
				CHECK(stored->genreIds[1] == 2);
			}
		}
	}

	void testAddAlbumWithMultipleValidMoodTags()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(2, "Calm"))
			== music::domain::AddMoodTagResult::Added);

		music::domain::Album album(10, "Album", {});
		album.moodTagIds = {1, 2};
		CHECK(collection.addAlbum(album) == music::domain::AddAlbumResult::Added);

		const auto stored = collection.findAlbum(10);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->moodTagIds.size() == 2);
			if (stored->moodTagIds.size() == 2)
			{
				CHECK(stored->moodTagIds[0] == 1);
				CHECK(stored->moodTagIds[1] == 2);
			}
		}
	}

	void testRejectAlbumWithDuplicateGenreIds()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(10, "Existing", {}))
			== music::domain::AddAlbumResult::Added);

		music::domain::Album incoming(20, "Duplicate Genre", {});
		incoming.genreIds = {1, 1};
		CHECK(collection.addAlbum(incoming)
			== music::domain::AddAlbumResult::DuplicateGenreId);

		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(!collection.findAlbum(20).has_value());
		const auto existing = collection.findAlbum(10);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->title == "Existing");
		}
	}

	void testRejectAlbumWithUnknownGenreId()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Existing", {}))
			== music::domain::AddAlbumResult::Added);

		music::domain::Album incoming(20, "Unknown Genre", {});
		incoming.genreIds = {999};
		CHECK(collection.addAlbum(incoming)
			== music::domain::AddAlbumResult::GenreNotFound);

		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(!collection.findAlbum(20).has_value());
		const auto existing = collection.findAlbum(10);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->title == "Existing");
		}
	}

	void testRejectAlbumWithDuplicateMoodTagIds()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(10, "Existing", {}))
			== music::domain::AddAlbumResult::Added);

		music::domain::Album incoming(20, "Duplicate Mood", {});
		incoming.moodTagIds = {1, 1};
		CHECK(collection.addAlbum(incoming)
			== music::domain::AddAlbumResult::DuplicateMoodTagId);

		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(!collection.findAlbum(20).has_value());
		const auto existing = collection.findAlbum(10);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->title == "Existing");
		}
	}

	void testRejectAlbumWithUnknownMoodTagId()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Existing", {}))
			== music::domain::AddAlbumResult::Added);

		music::domain::Album incoming(20, "Unknown Mood", {});
		incoming.moodTagIds = {999};
		CHECK(collection.addAlbum(incoming)
			== music::domain::AddAlbumResult::MoodTagNotFound);

		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(!collection.findAlbum(20).has_value());
		const auto existing = collection.findAlbum(10);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->title == "Existing");
		}
	}

	void testAddAlbumWithEmptyAssociationVectors()
	{
		music::domain::MusicCollection collection;
		const music::domain::Album album(10, "Unassociated Album", {});

		CHECK(album.artistIds.empty());
		CHECK(album.genreIds.empty());
		CHECK(album.moodTagIds.empty());
		CHECK(collection.addAlbum(album) == music::domain::AddAlbumResult::Added);
		CHECK(collection.findAlbum(10).has_value());
	}

	void testAddingAlbumCopiesInput()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(7, "Artist"))
			== music::domain::AddArtistResult::Added);
		music::domain::Album album(10, "Original", {7}, 2020);

		CHECK(collection.addAlbum(album) == music::domain::AddAlbumResult::Added);
		album.title = "Changed";

		const auto stored = collection.findAlbum(10);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->title == "Original");
		}
	}

	void testFindAlbumReturnsCopy()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Original", {}))
			== music::domain::AddAlbumResult::Added);

		auto found = collection.findAlbum(10);
		CHECK(found.has_value());
		if (found.has_value())
		{
			found->title = "Changed";
		}

		const auto stored = collection.findAlbum(10);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->title == "Original");
		}
	}

	void testAddFindAndAllowStandaloneSong()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);

		CHECK(collection.addSong(music::domain::Song(100, "Album Track", 1, 10))
			== music::domain::AddSongResult::Added);
		CHECK(collection.addSong(music::domain::Song(101, "Standalone Track"))
			== music::domain::AddSongResult::Added);

		const auto linkedSong = collection.findSong(100);
		CHECK(linkedSong.has_value());
		if (linkedSong.has_value())
		{
			CHECK(linkedSong->trackTitle == "Album Track");
			CHECK(linkedSong->trackNumber == 1);
			CHECK(linkedSong->albumId == 10);
		}

		const auto standaloneSong = collection.findSong(101);
		CHECK(standaloneSong.has_value());
		if (standaloneSong.has_value())
		{
			CHECK(standaloneSong->trackTitle == "Standalone Track");
			CHECK(!standaloneSong->albumId.has_value());
		}
		CHECK(!collection.findSong(999).has_value());
	}

	void testAddingSongCopiesInput()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);

		music::domain::Song song(100, "Original", 1, 10);
		CHECK(collection.addSong(song) == music::domain::AddSongResult::Added);
		song.trackTitle = "Changed";

		const auto stored = collection.findSong(100);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->trackTitle == "Original");
		}
	}

	void testFindSongReturnsCopy()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addSong(music::domain::Song(100, "Original"))
			== music::domain::AddSongResult::Added);

		auto found = collection.findSong(100);
		CHECK(found.has_value());
		if (found.has_value())
		{
			found->trackTitle = "Changed";
		}

		const auto stored = collection.findSong(100);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->trackTitle == "Original");
		}
	}

	void testRejectDuplicateSongId()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addSong(music::domain::Song(100, "Original"))
			== music::domain::AddSongResult::Added);
		CHECK(collection.addSong(music::domain::Song(100, "Replacement", 1, 999))
			== music::domain::AddSongResult::DuplicateId);

		const auto found = collection.findSong(100);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->trackTitle == "Original");
			CHECK(!found->albumId.has_value());
		}
	}

	void testRejectSongWithUnknownAlbum()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addSong(music::domain::Song(100, "Orphan Track", 1, 999))
			== music::domain::AddSongResult::AlbumNotFound);
		CHECK(!collection.findSong(100).has_value());
	}

	void testRetrieveAlbumSongsInInsertionOrder()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "First Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(20, "Second Album", {}))
			== music::domain::AddAlbumResult::Added);

		CHECK(collection.addSong(music::domain::Song(100, "First Track", 1, 10))
			== music::domain::AddSongResult::Added);
		CHECK(collection.addSong(music::domain::Song(200, "Other Album Track", 1, 20))
			== music::domain::AddSongResult::Added);
		CHECK(collection.addSong(music::domain::Song(101, "Second Track", 2, 10))
			== music::domain::AddSongResult::Added);

		const auto songs = collection.songsForAlbum(10);
		CHECK(songs.has_value());
		if (songs.has_value())
		{
			CHECK(songs->size() == 2);
			if (songs->size() == 2)
			{
				CHECK((*songs)[0].id == 100);
				CHECK((*songs)[1].id == 101);
			}
		}
	}

	void testSongsForAlbumReturnsCopies()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addSong(music::domain::Song(100, "Original", 1, 10))
			== music::domain::AddSongResult::Added);

		auto songs = collection.songsForAlbum(10);
		CHECK(songs.has_value());
		if (songs.has_value() && !songs->empty())
		{
			(*songs)[0].trackTitle = "Changed";
		}

		const auto stored = collection.findSong(100);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->trackTitle == "Original");
		}
	}

	void testGetAllAlbums()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "First", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(20, "Second", {}))
			== music::domain::AddAlbumResult::Added);

		const auto albums = collection.getAllAlbums();
		CHECK(albums.size() == 2);
		if (albums.size() == 2)
		{
			CHECK(albums[0].id == 10);
			CHECK(albums[1].id == 20);
		}
	}

	void testGetAllSongsIncludesStandaloneSongs()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addSong(music::domain::Song(100, "Album Track", 1, 10))
			== music::domain::AddSongResult::Added);
		CHECK(collection.addSong(music::domain::Song(101, "Standalone Track"))
			== music::domain::AddSongResult::Added);

		const auto songs = collection.getAllSongs();
		CHECK(songs.size() == 2);
		if (songs.size() == 2)
		{
			CHECK(songs[0].id == 100);
			CHECK(songs[1].id == 101);
			CHECK(!songs[1].albumId.has_value());
		}
	}

	void testGetAllReturnsCopies()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Original Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addSong(music::domain::Song(100, "Original Song", 1, 10))
			== music::domain::AddSongResult::Added);

		auto albums = collection.getAllAlbums();
		auto songs = collection.getAllSongs();
		CHECK(!albums.empty());
		CHECK(!songs.empty());
		if (!albums.empty())
		{
			albums[0].title = "Changed Album";
		}
		if (!songs.empty())
		{
			songs[0].trackTitle = "Changed Song";
		}

		const auto storedAlbum = collection.findAlbum(10);
		const auto storedSong = collection.findSong(100);
		CHECK(storedAlbum.has_value());
		CHECK(storedSong.has_value());
		if (storedAlbum.has_value())
		{
			CHECK(storedAlbum->title == "Original Album");
		}
		if (storedSong.has_value())
		{
			CHECK(storedSong->trackTitle == "Original Song");
		}
	}

	void testGetAllReturnsEmptyVectorsForEmptyCollection()
	{
		const music::domain::MusicCollection collection;

		CHECK(collection.getAllAlbums().empty());
		CHECK(collection.getAllSongs().empty());
	}

	void testDistinguishEmptyAlbumFromUnknownAlbum()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Empty Album", {}))
			== music::domain::AddAlbumResult::Added);

		const auto emptyAlbumSongs = collection.songsForAlbum(10);
		CHECK(emptyAlbumSongs.has_value());
		if (emptyAlbumSongs.has_value())
		{
			CHECK(emptyAlbumSongs->empty());
		}

		CHECK(!collection.songsForAlbum(999).has_value());
	}

	void testArtistAddFindListAndRename()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addArtist(music::domain::Artist(1, "  Miles Davis "))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Miles Davis"))
			== music::domain::AddArtistResult::Added);

		const auto found = collection.findArtist(1);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->id == 1);
			CHECK(found->displayName == "Miles Davis");
		}

		const auto artists = collection.getAllArtists();
		CHECK(artists.size() == 2);
		if (artists.size() == 2)
		{
			CHECK(artists[0].id == 1);
			CHECK(artists[1].id == 2);
			CHECK(artists[0].displayName == artists[1].displayName);
		}

		CHECK(collection.renameArtist(1, "  Miles Davis Quintet ")
			== music::domain::RenameArtistResult::Renamed);
		const auto renamed = collection.findArtist(1);
		CHECK(renamed.has_value());
		if (renamed.has_value())
		{
			CHECK(renamed->id == 1);
			CHECK(renamed->displayName == "Miles Davis Quintet");
		}
	}

	void testArtistLookupResultsAreCopies()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(1, "First Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Second Artist"))
			== music::domain::AddArtistResult::Added);

		auto found = collection.findArtist(1);
		CHECK(found.has_value());
		if (found.has_value())
		{
			found->displayName = "Changed Find Result";
		}

		const auto storedAfterFind = collection.findArtist(1);
		CHECK(storedAfterFind.has_value());
		if (storedAfterFind.has_value())
		{
			CHECK(storedAfterFind->displayName == "First Artist");
		}

		auto artists = collection.getAllArtists();
		CHECK(artists.size() == 2);
		if (artists.size() == 2)
		{
			artists[0].displayName = "Changed List Result";
		}

		const auto storedAfterList = collection.findArtist(1);
		CHECK(storedAfterList.has_value());
		if (storedAfterList.has_value())
		{
			CHECK(storedAfterList->displayName == "First Artist");
		}
	}

	void testRejectDuplicateArtistId()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addArtist(music::domain::Artist(1, "Miles Davis"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(1, "John Coltrane"))
			== music::domain::AddArtistResult::DuplicateId);

		const auto existing = collection.findArtist(1);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->displayName == "Miles Davis");
		}
		CHECK(collection.getAllArtists().size() == 1);
	}

	void testRejectEmptyAndWhitespaceOnlyArtistNames()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addArtist(music::domain::Artist(1, ""))
			== music::domain::AddArtistResult::EmptyName);
		CHECK(collection.addArtist(music::domain::Artist(2, " \t\n "))
			== music::domain::AddArtistResult::EmptyName);
		CHECK(collection.getAllArtists().empty());

		CHECK(collection.addArtist(music::domain::Artist(3, "Valid Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.renameArtist(3, "")
			== music::domain::RenameArtistResult::EmptyName);
		CHECK(collection.renameArtist(3, " \t\n ")
			== music::domain::RenameArtistResult::EmptyName);

		const auto unchanged = collection.findArtist(3);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->id == 3);
			CHECK(unchanged->displayName == "Valid Artist");
		}
	}

	void testRenameMissingArtistReturnsNotFound()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(1, "Miles Davis"))
			== music::domain::AddArtistResult::Added);

		CHECK(collection.renameArtist(999, "John Coltrane")
			== music::domain::RenameArtistResult::ArtistNotFound);

		const auto unchanged = collection.findArtist(1);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->id == 1);
			CHECK(unchanged->displayName == "Miles Davis");
		}
	}

	void testEmptyArtistResults()
	{
		const music::domain::MusicCollection collection;

		CHECK(!collection.findArtist(1).has_value());
		CHECK(collection.getAllArtists().empty());
	}

	void testAddArtistsToAlbumPreservesOrderAndRejectsDuplicates()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(1, "First Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Second Artist"))
			== music::domain::AddArtistResult::Added);

		CHECK(collection.addArtistToAlbum(10, 1)
			== music::domain::AddArtistToAlbumResult::Added);
		CHECK(collection.addArtistToAlbum(10, 2)
			== music::domain::AddArtistToAlbumResult::Added);
		CHECK(collection.addArtistToAlbum(10, 1)
			== music::domain::AddArtistToAlbumResult::AlreadyAssociated);

		const auto album = collection.findAlbum(10);
		CHECK(album.has_value());
		if (album.has_value())
		{
			CHECK(album->artistIds.size() == 2);
			if (album->artistIds.size() == 2)
			{
				CHECK(album->artistIds[0] == 1);
				CHECK(album->artistIds[1] == 2);
			}
		}
	}

	void testArtistAlbumAssociationValidation()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addArtistToAlbum(999, 999)
			== music::domain::AddArtistToAlbumResult::AlbumNotFound);
		CHECK(collection.removeArtistFromAlbum(999, 999)
			== music::domain::RemoveArtistFromAlbumResult::AlbumNotFound);

		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addArtistToAlbum(10, 999)
			== music::domain::AddArtistToAlbumResult::ArtistNotFound);
		CHECK(collection.removeArtistFromAlbum(10, 999)
			== music::domain::RemoveArtistFromAlbumResult::ArtistNotFound);
	}

	void testRemovingArtistFromAlbumPreservesOtherArtistsAndArtist()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(1, "First Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Second Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtistToAlbum(10, 1)
			== music::domain::AddArtistToAlbumResult::Added);
		CHECK(collection.addArtistToAlbum(10, 2)
			== music::domain::AddArtistToAlbumResult::Added);

		CHECK(collection.removeArtistFromAlbum(10, 1)
			== music::domain::RemoveArtistFromAlbumResult::Removed);
		CHECK(collection.removeArtistFromAlbum(10, 1)
			== music::domain::RemoveArtistFromAlbumResult::NotAssociated);

		const auto album = collection.findAlbum(10);
		CHECK(album.has_value());
		if (album.has_value())
		{
			CHECK(album->artistIds.size() == 1);
			if (album->artistIds.size() == 1)
			{
				CHECK(album->artistIds[0] == 2);
			}
		}
		CHECK(collection.findArtist(1).has_value());
	}

	void testArtistCanBeAssociatedWithMultipleAlbums()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "First Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(20, "Second Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(1, "Shared Artist"))
			== music::domain::AddArtistResult::Added);

		CHECK(collection.addArtistToAlbum(10, 1)
			== music::domain::AddArtistToAlbumResult::Added);
		CHECK(collection.addArtistToAlbum(20, 1)
			== music::domain::AddArtistToAlbumResult::Added);
		CHECK(collection.removeArtistFromAlbum(10, 1)
			== music::domain::RemoveArtistFromAlbumResult::Removed);

		const auto firstAlbum = collection.findAlbum(10);
		const auto secondAlbum = collection.findAlbum(20);
		CHECK(firstAlbum.has_value());
		CHECK(secondAlbum.has_value());
		if (firstAlbum.has_value())
		{
			CHECK(firstAlbum->artistIds.empty());
		}
		if (secondAlbum.has_value())
		{
			CHECK(secondAlbum->artistIds.size() == 1);
			if (secondAlbum->artistIds.size() == 1)
			{
				CHECK(secondAlbum->artistIds[0] == 1);
			}
		}
		CHECK(collection.findArtist(1).has_value());
	}

	void testArtistRenamePreservesAlbumAssociations()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(1, "Original Name"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(10, "First Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(20, "Second Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addArtistToAlbum(10, 1)
			== music::domain::AddArtistToAlbumResult::Added);
		CHECK(collection.addArtistToAlbum(20, 1)
			== music::domain::AddArtistToAlbumResult::Added);

		CHECK(collection.renameArtist(1, "Renamed Artist")
			== music::domain::RenameArtistResult::Renamed);
		const auto artist = collection.findArtist(1);
		CHECK(artist.has_value());
		if (artist.has_value())
		{
			CHECK(artist->displayName == "Renamed Artist");
		}

		const auto firstAlbum = collection.findAlbum(10);
		const auto secondAlbum = collection.findAlbum(20);
		CHECK(firstAlbum.has_value());
		CHECK(secondAlbum.has_value());
		if (firstAlbum.has_value())
		{
			CHECK(firstAlbum->artistIds.size() == 1);
			if (firstAlbum->artistIds.size() == 1)
			{
				CHECK(firstAlbum->artistIds[0] == 1);
			}
		}
		if (secondAlbum.has_value())
		{
			CHECK(secondAlbum->artistIds.size() == 1);
			if (secondAlbum->artistIds.size() == 1)
			{
				CHECK(secondAlbum->artistIds[0] == 1);
			}
		}
	}

	void testGenreAddFindListAndRename()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addGenre(music::domain::Genre(1, "  Jazz "))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(2, "Rock"))
			== music::domain::AddGenreResult::Added);

		const auto found = collection.findGenre(1);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->displayName == "Jazz");
		}

		const auto genres = collection.getAllGenres();
		CHECK(genres.size() == 2);
		if (genres.size() == 2)
		{
			CHECK(genres[0].id == 1);
			CHECK(genres[1].id == 2);
		}

		CHECK(collection.renameGenre(1, "  JAZZ Fusion ")
			== music::domain::RenameGenreResult::Renamed);
		const auto renamed = collection.findGenre(1);
		CHECK(renamed.has_value());
		if (renamed.has_value())
		{
			CHECK(renamed->displayName == "JAZZ Fusion");
		}
	}

	void testRejectDuplicateGenreIdAndName()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);

		CHECK(collection.addGenre(music::domain::Genre(1, "Rock"))
			== music::domain::AddGenreResult::DuplicateId);
		CHECK(collection.addGenre(music::domain::Genre(2, "  jAZz "))
			== music::domain::AddGenreResult::DuplicateName);
		CHECK(collection.getAllGenres().size() == 1);
		const auto existing = collection.findGenre(1);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->displayName == "Jazz");
		}
	}

	void testRejectDuplicateGenreNameWhenRenaming()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(2, "Rock"))
			== music::domain::AddGenreResult::Added);

		CHECK(collection.renameGenre(2, "  JAZZ ")
			== music::domain::RenameGenreResult::DuplicateName);
		const auto unchanged = collection.findGenre(2);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->displayName == "Rock");
		}
	}

	void testRenameMissingGenreReturnsNotFound()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);

		CHECK(collection.renameGenre(999, "Rock")
			== music::domain::RenameGenreResult::GenreNotFound);

		const auto unchanged = collection.findGenre(1);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->displayName == "Jazz");
		}
	}

	void testRenameGenreRejectsWhitespaceOnlyName()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);

		CHECK(collection.renameGenre(1, " \t\n ")
			== music::domain::RenameGenreResult::EmptyName);

		const auto unchanged = collection.findGenre(1);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->displayName == "Jazz");
		}
	}

	void testMoodTagAddFindListAndRename()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "  Dreamy "))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(2, "Energetic"))
			== music::domain::AddMoodTagResult::Added);

		const auto found = collection.findMoodTag(1);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->displayName == "Dreamy");
		}

		const auto moodTags = collection.getAllMoodTags();
		CHECK(moodTags.size() == 2);
		if (moodTags.size() == 2)
		{
			CHECK(moodTags[0].id == 1);
			CHECK(moodTags[1].id == 2);
		}

		CHECK(collection.renameMoodTag(1, "  CALM ")
			== music::domain::RenameMoodTagResult::Renamed);
		const auto renamed = collection.findMoodTag(1);
		CHECK(renamed.has_value());
		if (renamed.has_value())
		{
			CHECK(renamed->displayName == "CALM");
		}
	}

	void testRejectDuplicateMoodTagIdAndName()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);

		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Energetic"))
			== music::domain::AddMoodTagResult::DuplicateId);
		CHECK(collection.addMoodTag(music::domain::MoodTag(2, "  dREAMY "))
			== music::domain::AddMoodTagResult::DuplicateName);
		CHECK(collection.getAllMoodTags().size() == 1);
		const auto existing = collection.findMoodTag(1);
		CHECK(existing.has_value());
		if (existing.has_value())
		{
			CHECK(existing->displayName == "Dreamy");
		}
	}

	void testRejectDuplicateMoodTagNameWhenRenaming()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(2, "Energetic"))
			== music::domain::AddMoodTagResult::Added);

		CHECK(collection.renameMoodTag(2, "  dREAMY ")
			== music::domain::RenameMoodTagResult::DuplicateName);
		const auto unchanged = collection.findMoodTag(2);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->displayName == "Energetic");
		}
	}

	void testRenameMissingMoodTagReturnsNotFound()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);

		CHECK(collection.renameMoodTag(999, "Calm")
			== music::domain::RenameMoodTagResult::MoodTagNotFound);

		const auto unchanged = collection.findMoodTag(1);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->displayName == "Dreamy");
		}
	}

	void testRenameMoodTagRejectsWhitespaceOnlyName()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);

		CHECK(collection.renameMoodTag(1, " \t\n ")
			== music::domain::RenameMoodTagResult::EmptyName);

		const auto unchanged = collection.findMoodTag(1);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->displayName == "Dreamy");
		}
	}

	void testEmptyLabelResultsAndBlankNameRejection()
	{
		music::domain::MusicCollection collection;

		CHECK(!collection.findGenre(1).has_value());
		CHECK(collection.getAllGenres().empty());
		CHECK(!collection.findMoodTag(1).has_value());
		CHECK(collection.getAllMoodTags().empty());

		CHECK(collection.addGenre(music::domain::Genre(1, " \t\n "))
			== music::domain::AddGenreResult::EmptyName);
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, " \t\n "))
			== music::domain::AddMoodTagResult::EmptyName);
		CHECK(collection.getAllGenres().empty());
		CHECK(collection.getAllMoodTags().empty());
	}

	void testAlbumAssociationsStartEmptyAndAllowMultipleLabels()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(2, "Rock"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(2, "Energetic"))
			== music::domain::AddMoodTagResult::Added);

		const auto initiallyUnlabeled = collection.findAlbum(10);
		CHECK(initiallyUnlabeled.has_value());
		if (initiallyUnlabeled.has_value())
		{
			CHECK(initiallyUnlabeled->genreIds.empty());
			CHECK(initiallyUnlabeled->moodTagIds.empty());
		}

		CHECK(collection.addGenreToAlbum(10, 1)
			== music::domain::AddGenreToAlbumResult::Added);
		CHECK(collection.addGenreToAlbum(10, 2)
			== music::domain::AddGenreToAlbumResult::Added);
		CHECK(collection.addMoodTagToAlbum(10, 1)
			== music::domain::AddMoodTagToAlbumResult::Added);
		CHECK(collection.addMoodTagToAlbum(10, 2)
			== music::domain::AddMoodTagToAlbumResult::Added);

		const auto labeledAlbum = collection.findAlbum(10);
		CHECK(labeledAlbum.has_value());
		if (labeledAlbum.has_value())
		{
			CHECK(labeledAlbum->genreIds.size() == 2);
			if (labeledAlbum->genreIds.size() == 2)
			{
				CHECK(labeledAlbum->genreIds[0] == 1);
				CHECK(labeledAlbum->genreIds[1] == 2);
			}
			CHECK(labeledAlbum->moodTagIds.size() == 2);
			if (labeledAlbum->moodTagIds.size() == 2)
			{
				CHECK(labeledAlbum->moodTagIds[0] == 1);
				CHECK(labeledAlbum->moodTagIds[1] == 2);
			}
		}
	}

	void testAssociationValidationAndDuplicateRejection()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);

		CHECK(collection.addGenreToAlbum(999, 999)
			== music::domain::AddGenreToAlbumResult::AlbumNotFound);
		CHECK(collection.addGenreToAlbum(10, 999)
			== music::domain::AddGenreToAlbumResult::GenreNotFound);
		CHECK(collection.addGenreToAlbum(10, 1)
			== music::domain::AddGenreToAlbumResult::Added);
		CHECK(collection.addGenreToAlbum(10, 1)
			== music::domain::AddGenreToAlbumResult::AlreadyAssociated);

		CHECK(collection.addMoodTagToAlbum(999, 999)
			== music::domain::AddMoodTagToAlbumResult::AlbumNotFound);
		CHECK(collection.addMoodTagToAlbum(10, 999)
			== music::domain::AddMoodTagToAlbumResult::MoodTagNotFound);
		CHECK(collection.addMoodTagToAlbum(10, 1)
			== music::domain::AddMoodTagToAlbumResult::Added);
		CHECK(collection.addMoodTagToAlbum(10, 1)
			== music::domain::AddMoodTagToAlbumResult::AlreadyAssociated);
	}

	void testRemovingAssociationsPreservesOtherAssociationsAndLabels()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(2, "Rock"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(2, "Energetic"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addGenreToAlbum(10, 1)
			== music::domain::AddGenreToAlbumResult::Added);
		CHECK(collection.addGenreToAlbum(10, 2)
			== music::domain::AddGenreToAlbumResult::Added);
		CHECK(collection.addMoodTagToAlbum(10, 1)
			== music::domain::AddMoodTagToAlbumResult::Added);
		CHECK(collection.addMoodTagToAlbum(10, 2)
			== music::domain::AddMoodTagToAlbumResult::Added);

		CHECK(collection.removeGenreFromAlbum(10, 1)
			== music::domain::RemoveGenreFromAlbumResult::Removed);
		CHECK(collection.removeMoodTagFromAlbum(10, 1)
			== music::domain::RemoveMoodTagFromAlbumResult::Removed);

		const auto album = collection.findAlbum(10);
		CHECK(album.has_value());
		if (album.has_value())
		{
			CHECK(album->genreIds.size() == 1);
			if (album->genreIds.size() == 1)
			{
				CHECK(album->genreIds[0] == 2);
			}
			CHECK(album->moodTagIds.size() == 1);
			if (album->moodTagIds.size() == 1)
			{
				CHECK(album->moodTagIds[0] == 2);
			}
		}

		CHECK(collection.findGenre(1).has_value());
		CHECK(collection.findMoodTag(1).has_value());
		CHECK(collection.removeGenreFromAlbum(10, 1)
			== music::domain::RemoveGenreFromAlbumResult::NotAssociated);
		CHECK(collection.removeMoodTagFromAlbum(10, 1)
			== music::domain::RemoveMoodTagFromAlbumResult::NotAssociated);
		CHECK(collection.removeGenreFromAlbum(999, 999)
			== music::domain::RemoveGenreFromAlbumResult::AlbumNotFound);
		CHECK(collection.removeGenreFromAlbum(10, 999)
			== music::domain::RemoveGenreFromAlbumResult::GenreNotFound);
		CHECK(collection.removeMoodTagFromAlbum(999, 999)
			== music::domain::RemoveMoodTagFromAlbumResult::AlbumNotFound);
		CHECK(collection.removeMoodTagFromAlbum(10, 999)
			== music::domain::RemoveMoodTagFromAlbumResult::MoodTagNotFound);
	}

	void testAlbumsCanShareGenreIndependently()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "First Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(20, "Second Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(1, "Jazz"))
			== music::domain::AddGenreResult::Added);

		CHECK(collection.addGenreToAlbum(10, 1)
			== music::domain::AddGenreToAlbumResult::Added);
		CHECK(collection.addGenreToAlbum(20, 1)
			== music::domain::AddGenreToAlbumResult::Added);

		CHECK(collection.removeGenreFromAlbum(10, 1)
			== music::domain::RemoveGenreFromAlbumResult::Removed);

		const auto firstAlbum = collection.findAlbum(10);
		const auto secondAlbum = collection.findAlbum(20);
		CHECK(firstAlbum.has_value());
		CHECK(secondAlbum.has_value());
		if (firstAlbum.has_value())
		{
			CHECK(firstAlbum->genreIds.empty());
		}
		if (secondAlbum.has_value())
		{
			CHECK(secondAlbum->genreIds.size() == 1);
			if (secondAlbum->genreIds.size() == 1)
			{
				CHECK(secondAlbum->genreIds[0] == 1);
			}
		}
		CHECK(collection.findGenre(1).has_value());
	}

	void testMoodTagCanBeAssociatedWithMultipleAlbums()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "First Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(20, "Second Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);

		CHECK(collection.addMoodTagToAlbum(10, 1)
			== music::domain::AddMoodTagToAlbumResult::Added);
		CHECK(collection.addMoodTagToAlbum(20, 1)
			== music::domain::AddMoodTagToAlbumResult::Added);

		const auto firstBeforeRemoval = collection.findAlbum(10);
		const auto secondBeforeRemoval = collection.findAlbum(20);
		CHECK(firstBeforeRemoval.has_value());
		CHECK(secondBeforeRemoval.has_value());
		if (firstBeforeRemoval.has_value())
		{
			CHECK(firstBeforeRemoval->moodTagIds.size() == 1);
			if (firstBeforeRemoval->moodTagIds.size() == 1)
			{
				CHECK(firstBeforeRemoval->moodTagIds[0] == 1);
			}
		}
		if (secondBeforeRemoval.has_value())
		{
			CHECK(secondBeforeRemoval->moodTagIds.size() == 1);
			if (secondBeforeRemoval->moodTagIds.size() == 1)
			{
				CHECK(secondBeforeRemoval->moodTagIds[0] == 1);
			}
		}

		CHECK(collection.removeMoodTagFromAlbum(10, 1)
			== music::domain::RemoveMoodTagFromAlbumResult::Removed);
		const auto firstAfterRemoval = collection.findAlbum(10);
		const auto secondAfterRemoval = collection.findAlbum(20);
		CHECK(firstAfterRemoval.has_value());
		CHECK(secondAfterRemoval.has_value());
		if (firstAfterRemoval.has_value())
		{
			CHECK(firstAfterRemoval->moodTagIds.empty());
		}
		if (secondAfterRemoval.has_value())
		{
			CHECK(secondAfterRemoval->moodTagIds.size() == 1);
			if (secondAfterRemoval->moodTagIds.size() == 1)
			{
				CHECK(secondAfterRemoval->moodTagIds[0] == 1);
			}
		}
		CHECK(collection.findMoodTag(1).has_value());
	}

	void testRemoveAlbumAndAssociatedSongs()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(1, "Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(4, "Last Album Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(2, "Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(5, "Last Album Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(3, "Mood"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(
			6,
			"Last Album Mood"))
			== music::domain::AddMoodTagResult::Added);

		music::domain::Album removedAlbum(
			10,
			"Shared Title",
			{1, 4});
		removedAlbum.genreIds = {2, 5};
		removedAlbum.moodTagIds = {3, 6};
		CHECK(collection.addAlbum(removedAlbum)
			== music::domain::AddAlbumResult::Added);

		music::domain::Album unrelatedAlbum(20, "Shared Title", {1});
		unrelatedAlbum.genreIds = {2};
		unrelatedAlbum.moodTagIds = {3};
		CHECK(collection.addAlbum(unrelatedAlbum)
			== music::domain::AddAlbumResult::Added);

		CHECK(collection.addSong(music::domain::Song(100, "First Removed", 1, 10))
			== music::domain::AddSongResult::Added);
		CHECK(collection.addSong(music::domain::Song(101, "Second Removed", 2, 10))
			== music::domain::AddSongResult::Added);
		CHECK(collection.addSong(music::domain::Song(200, "Unrelated Song", 1, 20))
			== music::domain::AddSongResult::Added);
		CHECK(collection.addSong(music::domain::Song(300, "Standalone Song"))
			== music::domain::AddSongResult::Added);

		CHECK(collection.removeAlbum(999)
			== music::domain::RemoveAlbumResult::AlbumNotFound);
		CHECK(collection.getAllAlbums().size() == 2);
		CHECK(collection.getAllSongs().size() == 4);
		CHECK(collection.findAlbum(10).has_value());
		CHECK(collection.findAlbum(20).has_value());
		CHECK(collection.findSong(100).has_value());
		CHECK(collection.findSong(101).has_value());
		CHECK(collection.findSong(200).has_value());
		CHECK(collection.findSong(300).has_value());
		CHECK(collection.findArtist(1).has_value());
		CHECK(collection.findArtist(4).has_value());
		CHECK(collection.findGenre(2).has_value());
		CHECK(collection.findGenre(5).has_value());
		CHECK(collection.findMoodTag(3).has_value());
		CHECK(collection.findMoodTag(6).has_value());

		CHECK(collection.removeAlbum(10)
			== music::domain::RemoveAlbumResult::AlbumRemoved);
		const auto albums = collection.getAllAlbums();
		CHECK(albums.size() == 1);
		if (albums.size() == 1)
		{
			CHECK(albums[0].id == 20);
			CHECK(albums[0].title == "Shared Title");
		}
		CHECK(!collection.findAlbum(10).has_value());
		CHECK(collection.findAlbum(20).has_value());
		CHECK(collection.removeAlbum(10)
			== music::domain::RemoveAlbumResult::AlbumNotFound);
		CHECK(collection.getAllAlbums().size() == 1);

		const auto songs = collection.getAllSongs();
		CHECK(songs.size() == 2);
		CHECK(!collection.findSong(100).has_value());
		CHECK(!collection.findSong(101).has_value());
		const auto unrelatedSong = collection.findSong(200);
		CHECK(unrelatedSong.has_value());
		if (unrelatedSong.has_value())
		{
			CHECK(unrelatedSong->albumId == 20);
		}
		const auto standaloneSong = collection.findSong(300);
		CHECK(standaloneSong.has_value());
		if (standaloneSong.has_value())
		{
			CHECK(!standaloneSong->albumId.has_value());
		}

		CHECK(collection.findArtist(1).has_value());
		CHECK(collection.findArtist(4).has_value());
		CHECK(collection.findGenre(2).has_value());
		CHECK(collection.findGenre(5).has_value());
		CHECK(collection.findMoodTag(3).has_value());
		CHECK(collection.findMoodTag(6).has_value());
	}

	void testRemoveGenreAndAlbumAssociations()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(10, "Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(1, "Removed Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(2, "Kept Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(3, "Other Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(20, "Mood"))
			== music::domain::AddMoodTagResult::Added);

		music::domain::Album firstAlbum(100, "First", {10});
		firstAlbum.genreIds = {1, 2};
		firstAlbum.moodTagIds = {20};
		CHECK(collection.addAlbum(firstAlbum)
			== music::domain::AddAlbumResult::Added);
		music::domain::Album secondAlbum(200, "Second", {10});
		secondAlbum.genreIds = {3, 1};
		secondAlbum.moodTagIds = {20};
		CHECK(collection.addAlbum(secondAlbum)
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(300, "No Genre", {10}))
			== music::domain::AddAlbumResult::Added);

		CHECK(collection.removeGenre(999)
			== music::domain::RemoveGenreResult::GenreNotFound);
		CHECK(collection.getAllGenres().size() == 3);
		CHECK(collection.findGenre(1).has_value());
		CHECK(collection.findGenre(2).has_value());
		CHECK(collection.findGenre(3).has_value());
		const auto unchangedFirst = collection.findAlbum(100);
		CHECK(unchangedFirst.has_value());
		if (unchangedFirst.has_value())
		{
			CHECK(unchangedFirst->genreIds.size() == 2);
			if (unchangedFirst->genreIds.size() == 2)
			{
				CHECK(unchangedFirst->genreIds[0] == 1);
				CHECK(unchangedFirst->genreIds[1] == 2);
			}
		}
		const auto unchangedSecond = collection.findAlbum(200);
		CHECK(unchangedSecond.has_value());
		if (unchangedSecond.has_value())
		{
			CHECK(unchangedSecond->genreIds.size() == 2);
			if (unchangedSecond->genreIds.size() == 2)
			{
				CHECK(unchangedSecond->genreIds[0] == 3);
				CHECK(unchangedSecond->genreIds[1] == 1);
			}
		}
		CHECK(collection.findArtist(10).has_value());
		CHECK(collection.findMoodTag(20).has_value());

		CHECK(collection.removeGenre(1)
			== music::domain::RemoveGenreResult::GenreRemoved);
		CHECK(!collection.findGenre(1).has_value());
		CHECK(collection.findGenre(2).has_value());
		CHECK(collection.findGenre(3).has_value());
		CHECK(collection.getAllAlbums().size() == 3);

		const auto first = collection.findAlbum(100);
		CHECK(first.has_value());
		if (first.has_value())
		{
			CHECK(first->genreIds.size() == 1);
			if (first->genreIds.size() == 1)
			{
				CHECK(first->genreIds[0] == 2);
			}
			CHECK(first->moodTagIds.size() == 1);
			if (first->moodTagIds.size() == 1)
			{
				CHECK(first->moodTagIds[0] == 20);
			}
		}
		const auto second = collection.findAlbum(200);
		CHECK(second.has_value());
		if (second.has_value())
		{
			CHECK(second->genreIds.size() == 1);
			if (second->genreIds.size() == 1)
			{
				CHECK(second->genreIds[0] == 3);
			}
		}
		const auto noGenre = collection.findAlbum(300);
		CHECK(noGenre.has_value());
		if (noGenre.has_value())
		{
			CHECK(noGenre->genreIds.empty());
		}
		CHECK(collection.findArtist(10).has_value());
		CHECK(collection.findMoodTag(20).has_value());
	}

	void testRemoveMoodTagAndAlbumAssociations()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(10, "Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(20, "Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(1, "Removed Mood"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(2, "Kept Mood"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(3, "Other Mood"))
			== music::domain::AddMoodTagResult::Added);

		music::domain::Album firstAlbum(100, "First", {10});
		firstAlbum.genreIds = {20};
		firstAlbum.moodTagIds = {1, 2};
		CHECK(collection.addAlbum(firstAlbum)
			== music::domain::AddAlbumResult::Added);
		music::domain::Album secondAlbum(200, "Second", {10});
		secondAlbum.genreIds = {20};
		secondAlbum.moodTagIds = {3, 1};
		CHECK(collection.addAlbum(secondAlbum)
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(300, "No Mood", {10}))
			== music::domain::AddAlbumResult::Added);

		CHECK(collection.removeMoodTag(999)
			== music::domain::RemoveMoodTagResult::MoodTagNotFound);
		CHECK(collection.getAllMoodTags().size() == 3);
		CHECK(collection.findMoodTag(1).has_value());
		CHECK(collection.findMoodTag(2).has_value());
		CHECK(collection.findMoodTag(3).has_value());
		const auto unchangedFirst = collection.findAlbum(100);
		CHECK(unchangedFirst.has_value());
		if (unchangedFirst.has_value())
		{
			CHECK(unchangedFirst->moodTagIds.size() == 2);
			if (unchangedFirst->moodTagIds.size() == 2)
			{
				CHECK(unchangedFirst->moodTagIds[0] == 1);
				CHECK(unchangedFirst->moodTagIds[1] == 2);
			}
		}
		const auto unchangedSecond = collection.findAlbum(200);
		CHECK(unchangedSecond.has_value());
		if (unchangedSecond.has_value())
		{
			CHECK(unchangedSecond->moodTagIds.size() == 2);
			if (unchangedSecond->moodTagIds.size() == 2)
			{
				CHECK(unchangedSecond->moodTagIds[0] == 3);
				CHECK(unchangedSecond->moodTagIds[1] == 1);
			}
		}
		CHECK(collection.findArtist(10).has_value());
		CHECK(collection.findGenre(20).has_value());

		CHECK(collection.removeMoodTag(1)
			== music::domain::RemoveMoodTagResult::MoodTagRemoved);
		CHECK(!collection.findMoodTag(1).has_value());
		CHECK(collection.findMoodTag(2).has_value());
		CHECK(collection.findMoodTag(3).has_value());
		CHECK(collection.getAllAlbums().size() == 3);

		const auto first = collection.findAlbum(100);
		CHECK(first.has_value());
		if (first.has_value())
		{
			CHECK(first->moodTagIds.size() == 1);
			if (first->moodTagIds.size() == 1)
			{
				CHECK(first->moodTagIds[0] == 2);
			}
			CHECK(first->genreIds.size() == 1);
			if (first->genreIds.size() == 1)
			{
				CHECK(first->genreIds[0] == 20);
			}
		}
		const auto second = collection.findAlbum(200);
		CHECK(second.has_value());
		if (second.has_value())
		{
			CHECK(second->moodTagIds.size() == 1);
			if (second->moodTagIds.size() == 1)
			{
				CHECK(second->moodTagIds[0] == 3);
			}
		}
		const auto noMood = collection.findAlbum(300);
		CHECK(noMood.has_value());
		if (noMood.has_value())
		{
			CHECK(noMood->moodTagIds.empty());
		}
		CHECK(collection.findArtist(10).has_value());
		CHECK(collection.findGenre(20).has_value());
	}

	void populateBatchBaseline(music::domain::MusicCollection& collection)
	{
		CHECK(collection.addArtist(music::domain::Artist(
			10,
			"Existing Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(
			20,
			"Existing Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(
			30,
			"Existing Mood"))
			== music::domain::AddMoodTagResult::Added);

		music::domain::Album existingAlbum(
			40,
			"Existing Album",
			{10},
			2000);
		existingAlbum.genreIds = {20};
		existingAlbum.moodTagIds = {30};
		CHECK(collection.addAlbum(existingAlbum)
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addSong(music::domain::Song(
			50,
			"Existing Song",
			1,
			40))
			== music::domain::AddSongResult::Added);
	}

	void checkBatchBaselineUnchanged(
		const music::domain::MusicCollection& collection)
	{
		const auto albums = collection.getAllAlbums();
		CHECK(albums.size() == 1);
		if (albums.size() == 1)
		{
			CHECK(albums[0].id == 40);
			CHECK(albums[0].title == "Existing Album");
			CHECK(albums[0].artistIds.size() == 1);
			if (albums[0].artistIds.size() == 1)
			{
				CHECK(albums[0].artistIds[0] == 10);
			}
			CHECK(albums[0].releaseYear == 2000);
			CHECK(albums[0].genreIds.size() == 1);
			if (albums[0].genreIds.size() == 1)
			{
				CHECK(albums[0].genreIds[0] == 20);
			}
			CHECK(albums[0].moodTagIds.size() == 1);
			if (albums[0].moodTagIds.size() == 1)
			{
				CHECK(albums[0].moodTagIds[0] == 30);
			}
		}

		const auto songs = collection.getAllSongs();
		CHECK(songs.size() == 1);
		if (songs.size() == 1)
		{
			CHECK(songs[0].id == 50);
			CHECK(songs[0].trackTitle == "Existing Song");
			CHECK(songs[0].albumId == 40);
		}

		const auto artists = collection.getAllArtists();
		CHECK(artists.size() == 1);
		if (artists.size() == 1)
		{
			CHECK(artists[0].id == 10);
			CHECK(artists[0].displayName == "Existing Artist");
		}

		const auto genres = collection.getAllGenres();
		CHECK(genres.size() == 1);
		if (genres.size() == 1)
		{
			CHECK(genres[0].id == 20);
			CHECK(genres[0].displayName == "Existing Genre");
		}

		const auto moodTags = collection.getAllMoodTags();
		CHECK(moodTags.size() == 1);
		if (moodTags.size() == 1)
		{
			CHECK(moodTags[0].id == 30);
			CHECK(moodTags[0].displayName == "Existing Mood");
		}
	}

	void testAddAlbumBatchWithAllEntityTypes()
	{
		music::domain::MusicCollection collection;
		populateBatchBaseline(collection);

		music::domain::Album album(
			41,
			" \t Batch Album \n",
			{11, 10},
			2024);
		album.genreIds = {21, 20};
		album.moodTagIds = {31, 30};

		const auto result = collection.addAlbumWithEntities(
			album,
			{
				music::domain::Artist(11, " \tNew Artist  \n"),
				music::domain::Artist(12, "Second Artist")
			},
			{
				music::domain::Genre(21, " New Genre \t")
			},
			{
				music::domain::MoodTag(31, " New Mood \n")
			});

		CHECK(result.status == music::domain::AddAlbumBatchStatus::Added);
		CHECK(!result.artistResult.has_value());
		CHECK(!result.genreResult.has_value());
		CHECK(!result.moodTagResult.has_value());
		CHECK(!result.albumResult.has_value());

		const auto stored = collection.findAlbum(41);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->title == "Batch Album");
			CHECK(stored->artistIds.size() == 2);
			if (stored->artistIds.size() == 2)
			{
				CHECK(stored->artistIds[0] == 11);
				CHECK(stored->artistIds[1] == 10);
			}
			CHECK(stored->genreIds.size() == 2);
			if (stored->genreIds.size() == 2)
			{
				CHECK(stored->genreIds[0] == 21);
				CHECK(stored->genreIds[1] == 20);
			}
			CHECK(stored->moodTagIds.size() == 2);
			if (stored->moodTagIds.size() == 2)
			{
				CHECK(stored->moodTagIds[0] == 31);
				CHECK(stored->moodTagIds[1] == 30);
			}
		}

		const auto artists = collection.getAllArtists();
		CHECK(artists.size() == 3);
		if (artists.size() == 3)
		{
			CHECK(artists[1].id == 11);
			CHECK(artists[1].displayName == "New Artist");
			CHECK(artists[2].id == 12);
			CHECK(artists[2].displayName == "Second Artist");
		}

		const auto genres = collection.getAllGenres();
		CHECK(genres.size() == 2);
		if (genres.size() == 2)
		{
			CHECK(genres[1].id == 21);
			CHECK(genres[1].displayName == "New Genre");
		}

		const auto moodTags = collection.getAllMoodTags();
		CHECK(moodTags.size() == 2);
		if (moodTags.size() == 2)
		{
			CHECK(moodTags[1].id == 31);
			CHECK(moodTags[1].displayName == "New Mood");
		}
	}

	void testAddAlbumBatchWithAlbumOnly()
	{
		music::domain::MusicCollection collection;
		const auto result = collection.addAlbumWithEntities(
			music::domain::Album(1, "Album Only", {}),
			{},
			{},
			{});

		CHECK(result.status == music::domain::AddAlbumBatchStatus::Added);
		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(collection.getAllArtists().empty());
		CHECK(collection.getAllGenres().empty());
		CHECK(collection.getAllMoodTags().empty());
	}

	void testAlbumBatchInvalidArtistLeavesCatalogUnchanged()
	{
		music::domain::MusicCollection collection;
		populateBatchBaseline(collection);

		music::domain::Album album(41, "New Album", {11, 10}, 2024);
		album.genreIds = {21};
		album.moodTagIds = {31};
		const auto result = collection.addAlbumWithEntities(
			album,
			{music::domain::Artist(11, " \t ")},
			{music::domain::Genre(21, "New Genre")},
			{music::domain::MoodTag(31, "New Mood")});

		CHECK(result.status
			== music::domain::AddAlbumBatchStatus::ArtistRejected);
		CHECK(result.artistResult == music::domain::AddArtistResult::EmptyName);
		checkBatchBaselineUnchanged(collection);
	}

	void testAlbumBatchInvalidGenreLeavesCatalogUnchanged()
	{
		music::domain::MusicCollection collection;
		populateBatchBaseline(collection);

		music::domain::Album album(41, "New Album", {11, 10}, 2024);
		album.genreIds = {21};
		album.moodTagIds = {31};
		const auto result = collection.addAlbumWithEntities(
			album,
			{music::domain::Artist(11, "New Artist")},
			{music::domain::Genre(21, " \t ")},
			{music::domain::MoodTag(31, "New Mood")});

		CHECK(result.status
			== music::domain::AddAlbumBatchStatus::GenreRejected);
		CHECK(result.genreResult == music::domain::AddGenreResult::EmptyName);
		checkBatchBaselineUnchanged(collection);
	}

	void testAlbumBatchInvalidMoodTagLeavesCatalogUnchanged()
	{
		music::domain::MusicCollection collection;
		populateBatchBaseline(collection);

		music::domain::Album album(41, "New Album", {11, 10}, 2024);
		album.genreIds = {21};
		album.moodTagIds = {31};
		const auto result = collection.addAlbumWithEntities(
			album,
			{music::domain::Artist(11, "New Artist")},
			{music::domain::Genre(21, "New Genre")},
			{music::domain::MoodTag(31, " \t ")});

		CHECK(result.status
			== music::domain::AddAlbumBatchStatus::MoodTagRejected);
		CHECK(result.moodTagResult
			== music::domain::AddMoodTagResult::EmptyName);
		checkBatchBaselineUnchanged(collection);
	}

	void testAlbumBatchInvalidTitleLeavesCatalogUnchanged()
	{
		music::domain::MusicCollection collection;
		populateBatchBaseline(collection);

		music::domain::Album album(41, " \t\r\n ", {11, 10}, 2024);
		album.genreIds = {21};
		album.moodTagIds = {31};
		const auto result = collection.addAlbumWithEntities(
			album,
			{music::domain::Artist(11, "New Artist")},
			{music::domain::Genre(21, "New Genre")},
			{music::domain::MoodTag(31, "New Mood")});

		CHECK(result.status
			== music::domain::AddAlbumBatchStatus::AlbumRejected);
		CHECK(result.albumResult == music::domain::AddAlbumResult::EmptyTitle);
		checkBatchBaselineUnchanged(collection);
	}

	void testAlbumBatchInvalidReleaseYearLeavesCatalogUnchanged()
	{
		music::domain::MusicCollection collection;
		populateBatchBaseline(collection);

		music::domain::Album album(
			41,
			"Invalid Release Year",
			{11},
			0);
		album.genreIds = {21};
		album.moodTagIds = {31};

		const auto result = collection.addAlbumWithEntities(
			album,
			{music::domain::Artist(11, "Staged Artist")},
			{music::domain::Genre(21, "Staged Genre")},
			{music::domain::MoodTag(31, "Staged Mood")});

		CHECK(result.status
			== music::domain::AddAlbumBatchStatus::AlbumRejected);
		CHECK(result.albumResult
			== music::domain::AddAlbumResult::InvalidReleaseYear);
		checkBatchBaselineUnchanged(collection);
		CHECK(!collection.findArtist(11).has_value());
		CHECK(!collection.findGenre(21).has_value());
		CHECK(!collection.findMoodTag(31).has_value());
		CHECK(!collection.findAlbum(41).has_value());
	}

	void testAlbumBatchMissingAssociationsLeaveCatalogUnchanged()
	{
		music::domain::MusicCollection collection;
		populateBatchBaseline(collection);

		music::domain::Album missingArtist(41, "Missing Artist", {999});
		auto result = collection.addAlbumWithEntities(
			missingArtist,
			{},
			{},
			{});
		CHECK(result.status == music::domain::AddAlbumBatchStatus::AlbumRejected);
		CHECK(result.albumResult == music::domain::AddAlbumResult::ArtistNotFound);
		checkBatchBaselineUnchanged(collection);

		music::domain::Album missingGenre(42, "Missing Genre", {10});
		missingGenre.genreIds = {999};
		result = collection.addAlbumWithEntities(
			missingGenre,
			{},
			{},
			{});
		CHECK(result.status == music::domain::AddAlbumBatchStatus::AlbumRejected);
		CHECK(result.albumResult == music::domain::AddAlbumResult::GenreNotFound);
		checkBatchBaselineUnchanged(collection);

		music::domain::Album missingMoodTag(43, "Missing Mood", {10});
		missingMoodTag.moodTagIds = {999};
		result = collection.addAlbumWithEntities(
			missingMoodTag,
			{},
			{},
			{});
		CHECK(result.status == music::domain::AddAlbumBatchStatus::AlbumRejected);
		CHECK(result.albumResult
			== music::domain::AddAlbumResult::MoodTagNotFound);
		checkBatchBaselineUnchanged(collection);
	}

	void testAlbumBatchDuplicateAssociationsLeaveCatalogUnchanged()
	{
		music::domain::MusicCollection collection;
		populateBatchBaseline(collection);

		music::domain::Album duplicateArtists(41, "Duplicate Artists", {10, 10});
		auto result = collection.addAlbumWithEntities(
			duplicateArtists,
			{},
			{},
			{});
		CHECK(result.status == music::domain::AddAlbumBatchStatus::AlbumRejected);
		CHECK(result.albumResult
			== music::domain::AddAlbumResult::DuplicateArtistId);
		checkBatchBaselineUnchanged(collection);

		music::domain::Album duplicateGenres(42, "Duplicate Genres", {10});
		duplicateGenres.genreIds = {20, 20};
		result = collection.addAlbumWithEntities(
			duplicateGenres,
			{},
			{},
			{});
		CHECK(result.status == music::domain::AddAlbumBatchStatus::AlbumRejected);
		CHECK(result.albumResult
			== music::domain::AddAlbumResult::DuplicateGenreId);
		checkBatchBaselineUnchanged(collection);

		music::domain::Album duplicateMoodTags(43, "Duplicate MoodTags", {10});
		duplicateMoodTags.moodTagIds = {30, 30};
		result = collection.addAlbumWithEntities(
			duplicateMoodTags,
			{},
			{},
			{});
		CHECK(result.status == music::domain::AddAlbumBatchStatus::AlbumRejected);
		CHECK(result.albumResult
			== music::domain::AddAlbumResult::DuplicateMoodTagId);
		checkBatchBaselineUnchanged(collection);
	}

	void runTest(const char* name, void (*test)())
	{
		const int failuresBefore = failures;
		test();
		std::cout << (failures == failuresBefore ? "[PASS] " : "[FAIL] ")
			<< name << '\n';
	}
}

int main()
{
	runTest("add and find album", testAddAndFindAlbum);
	runTest("reject duplicate album ID", testRejectDuplicateAlbumId);
	runTest("duplicate album titles are allowed", testDuplicateAlbumTitlesAreAllowed);
	runTest("reject empty Album title", testRejectEmptyAlbumTitle);
	runTest("reject whitespace-only Album titles", testRejectWhitespaceOnlyAlbumTitles);
	runTest("trim Album title and preserve internal content",
		testAlbumTitleTrimmingPreservesInternalContent);
	runTest("Album release year validation",
		testAlbumReleaseYearValidation);
	runTest("duplicate Album ID precedes empty title validation",
		testDuplicateAlbumIdPrecedesEmptyTitleValidation);
	runTest("reject album with duplicate artist IDs", testRejectAlbumWithDuplicateArtistIds);
	runTest("reject album with unknown artist ID", testRejectAlbumWithUnknownArtistId);
	runTest("add album with multiple valid artists", testAddAlbumWithMultipleValidArtists);
	runTest("add album with multiple valid genres", testAddAlbumWithMultipleValidGenres);
	runTest("add album with multiple valid mood tags", testAddAlbumWithMultipleValidMoodTags);
	runTest("reject album with duplicate genre IDs", testRejectAlbumWithDuplicateGenreIds);
	runTest("reject album with unknown genre ID", testRejectAlbumWithUnknownGenreId);
	runTest("reject album with duplicate mood tag IDs", testRejectAlbumWithDuplicateMoodTagIds);
	runTest("reject album with unknown mood tag ID", testRejectAlbumWithUnknownMoodTagId);
	runTest("add album with empty association vectors", testAddAlbumWithEmptyAssociationVectors);
	runTest("adding album copies input", testAddingAlbumCopiesInput);
	runTest("find album returns copy", testFindAlbumReturnsCopy);
	runTest("add, find, and allow standalone song", testAddFindAndAllowStandaloneSong);
	runTest("adding song copies input", testAddingSongCopiesInput);
	runTest("find song returns copy", testFindSongReturnsCopy);
	runTest("reject duplicate song ID", testRejectDuplicateSongId);
	runTest("reject song with unknown album", testRejectSongWithUnknownAlbum);
	runTest("retrieve album songs in insertion order", testRetrieveAlbumSongsInInsertionOrder);
	runTest("songs for album returns copies", testSongsForAlbumReturnsCopies);
	runTest("get all albums", testGetAllAlbums);
	runTest("get all songs includes standalone songs", testGetAllSongsIncludesStandaloneSongs);
	runTest("get all methods return copies", testGetAllReturnsCopies);
	runTest("get all methods return empty vectors", testGetAllReturnsEmptyVectorsForEmptyCollection);
	runTest("distinguish empty album from unknown album", testDistinguishEmptyAlbumFromUnknownAlbum);
	runTest("artist add, find, list, and rename", testArtistAddFindListAndRename);
	runTest("artist lookup results are copies", testArtistLookupResultsAreCopies);
	runTest("reject duplicate artist ID", testRejectDuplicateArtistId);
	runTest("reject empty and whitespace-only artist names", testRejectEmptyAndWhitespaceOnlyArtistNames);
	runTest("rename missing artist returns not found", testRenameMissingArtistReturnsNotFound);
	runTest("empty artist results", testEmptyArtistResults);
	runTest("add artists to album preserves order and rejects duplicates", testAddArtistsToAlbumPreservesOrderAndRejectsDuplicates);
	runTest("artist album association validation", testArtistAlbumAssociationValidation);
	runTest("removing artist from album preserves other artists and Artist", testRemovingArtistFromAlbumPreservesOtherArtistsAndArtist);
	runTest("artist can be associated with multiple albums", testArtistCanBeAssociatedWithMultipleAlbums);
	runTest("artist rename preserves album associations", testArtistRenamePreservesAlbumAssociations);
	runTest("genre add, find, list, and rename", testGenreAddFindListAndRename);
	runTest("reject duplicate genre ID and name", testRejectDuplicateGenreIdAndName);
	runTest("reject duplicate genre name when renaming", testRejectDuplicateGenreNameWhenRenaming);
	runTest("rename missing genre returns not found", testRenameMissingGenreReturnsNotFound);
	runTest("rename genre rejects whitespace-only name", testRenameGenreRejectsWhitespaceOnlyName);
	runTest("mood tag add, find, list, and rename", testMoodTagAddFindListAndRename);
	runTest("reject duplicate mood tag ID and name", testRejectDuplicateMoodTagIdAndName);
	runTest("reject duplicate mood tag name when renaming", testRejectDuplicateMoodTagNameWhenRenaming);
	runTest("rename missing mood tag returns not found", testRenameMissingMoodTagReturnsNotFound);
	runTest("rename mood tag rejects whitespace-only name", testRenameMoodTagRejectsWhitespaceOnlyName);
	runTest("empty label results and blank name rejection", testEmptyLabelResultsAndBlankNameRejection);
	runTest("album associations start empty and allow multiple labels", testAlbumAssociationsStartEmptyAndAllowMultipleLabels);
	runTest("association validation and duplicate rejection", testAssociationValidationAndDuplicateRejection);
	runTest("removing associations preserves other associations and labels", testRemovingAssociationsPreservesOtherAssociationsAndLabels);
	runTest("albums can share genre independently", testAlbumsCanShareGenreIndependently);
	runTest("mood tag can be associated with multiple albums", testMoodTagCanBeAssociatedWithMultipleAlbums);
	runTest("remove album and associated songs", testRemoveAlbumAndAssociatedSongs);
	runTest("remove genre and album associations", testRemoveGenreAndAlbumAssociations);
	runTest("remove mood tag and album associations", testRemoveMoodTagAndAlbumAssociations);
	runTest("add Album batch with all entity types",
		testAddAlbumBatchWithAllEntityTypes);
	runTest("add Album batch with Album only",
		testAddAlbumBatchWithAlbumOnly);
	runTest("invalid Artist leaves Album batch unchanged",
		testAlbumBatchInvalidArtistLeavesCatalogUnchanged);
	runTest("invalid Genre leaves Album batch unchanged",
		testAlbumBatchInvalidGenreLeavesCatalogUnchanged);
	runTest("invalid MoodTag leaves Album batch unchanged",
		testAlbumBatchInvalidMoodTagLeavesCatalogUnchanged);
	runTest("invalid Album title leaves Album batch unchanged",
		testAlbumBatchInvalidTitleLeavesCatalogUnchanged);
	runTest("invalid release year leaves Album batch unchanged",
		testAlbumBatchInvalidReleaseYearLeavesCatalogUnchanged);
	runTest("missing Album associations leave batch unchanged",
		testAlbumBatchMissingAssociationsLeaveCatalogUnchanged);
	runTest("duplicate Album associations leave batch unchanged",
		testAlbumBatchDuplicateAssociationsLeaveCatalogUnchanged);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
