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
	runTest("add, find, and allow standalone song", testAddFindAndAllowStandaloneSong);
	runTest("reject duplicate song ID", testRejectDuplicateSongId);
	runTest("reject song with unknown album", testRejectSongWithUnknownAlbum);
	runTest("retrieve album songs in insertion order", testRetrieveAlbumSongsInInsertionOrder);
	runTest("distinguish empty album from unknown album", testDistinguishEmptyAlbumFromUnknownAlbum);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
