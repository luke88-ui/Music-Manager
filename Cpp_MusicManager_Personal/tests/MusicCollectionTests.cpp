#include "domain/MusicCollection.h"

#include <iostream>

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
		const music::domain::Album album(10, "Album", "Artist", 2020);

		CHECK(collection.addAlbum(album) == music::domain::AddAlbumResult::Added);

		const auto found = collection.findAlbum(10);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->title == "Album");
			CHECK(found->artistName == "Artist");
			CHECK(found->releaseYear == 2020);
		}
		CHECK(!collection.findAlbum(999).has_value());
	}

	void testRejectDuplicateAlbumId()
	{
		music::domain::MusicCollection collection;

		CHECK(collection.addAlbum(music::domain::Album(10, "Original", "Artist"))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(10, "Replacement", "Other"))
			== music::domain::AddAlbumResult::DuplicateId);

		const auto found = collection.findAlbum(10);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->title == "Original");
			CHECK(found->artistName == "Artist");
		}
	}

	void testAddingAlbumCopiesInput()
	{
		music::domain::MusicCollection collection;
		music::domain::Album album(10, "Original", "Artist", 2020);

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
		CHECK(collection.addAlbum(music::domain::Album(10, "Original", "Artist"))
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
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", "Artist"))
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
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", "Artist"))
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
		CHECK(collection.addAlbum(music::domain::Album(10, "First Album", "Artist"))
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addAlbum(music::domain::Album(20, "Second Album", "Artist"))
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
		CHECK(collection.addAlbum(music::domain::Album(10, "Album", "Artist"))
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

	void testDistinguishEmptyAlbumFromUnknownAlbum()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Empty Album", "Artist"))
			== music::domain::AddAlbumResult::Added);

		const auto emptyAlbumSongs = collection.songsForAlbum(10);
		CHECK(emptyAlbumSongs.has_value());
		if (emptyAlbumSongs.has_value())
		{
			CHECK(emptyAlbumSongs->empty());
		}

		CHECK(!collection.songsForAlbum(999).has_value());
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
	runTest("adding album copies input", testAddingAlbumCopiesInput);
	runTest("find album returns copy", testFindAlbumReturnsCopy);
	runTest("add, find, and allow standalone song", testAddFindAndAllowStandaloneSong);
	runTest("adding song copies input", testAddingSongCopiesInput);
	runTest("find song returns copy", testFindSongReturnsCopy);
	runTest("reject duplicate song ID", testRejectDuplicateSongId);
	runTest("reject song with unknown album", testRejectSongWithUnknownAlbum);
	runTest("retrieve album songs in insertion order", testRetrieveAlbumSongsInInsertionOrder);
	runTest("songs for album returns copies", testSongsForAlbumReturnsCopies);
	runTest("distinguish empty album from unknown album", testDistinguishEmptyAlbumFromUnknownAlbum);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
