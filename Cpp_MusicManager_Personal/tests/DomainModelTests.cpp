#include "domain/Album.h"
#include "domain/Artist.h"
#include "domain/Song.h"

#include <iostream>
#include <optional>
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

	void testAlbumFields()
	{
		const music::domain::Album album(42, "Kind of Blue", {7, 8});

		CHECK(album.id == 42);
		CHECK(album.title == "Kind of Blue");
		CHECK(album.artistIds.size() == 2);
		if (album.artistIds.size() == 2)
		{
			CHECK(album.artistIds[0] == 7);
			CHECK(album.artistIds[1] == 8);
		}
		CHECK(!album.releaseYear.has_value());

		const music::domain::Album datedAlbum(43, "Blue Train", {9}, 1957);
		CHECK(datedAlbum.releaseYear == 1957);
	}

	void testArtistFields()
	{
		const music::domain::Artist artist(42, "Miles Davis");

		CHECK(artist.id == 42);
		CHECK(artist.displayName == "Miles Davis");
	}

	void testSongFields()
	{
		const music::domain::Song song(1001, "So What", 1, 42);

		CHECK(song.id == 1001);
		CHECK(song.trackTitle == "So What");
		CHECK(song.trackNumber == 1);
		CHECK(song.albumId == 42);
	}

	void testStandaloneSong()
	{
		const music::domain::Song song(2001, "Standalone Track");

		CHECK(song.id == 2001);
		CHECK(song.trackTitle == "Standalone Track");
		CHECK(!song.trackNumber.has_value());
		CHECK(!song.albumId.has_value());
	}

	void testMultipleSongsCanReferenceOneAlbum()
	{
		const music::domain::Album album(55, "Album", {});
		const music::domain::Song firstSong(3001, "First Track", 1, album.id);
		const music::domain::Song secondSong(3002, "Second Track", 2, album.id);

		CHECK(firstSong.albumId == album.id);
		CHECK(secondSong.albumId == album.id);
		CHECK(firstSong.albumId == secondSong.albumId);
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
	runTest("album fields and artist IDs", testAlbumFields);
	runTest("artist fields", testArtistFields);
	runTest("song fields and album reference", testSongFields);
	runTest("standalone song", testStandaloneSong);
	runTest("multiple songs reference one album", testMultipleSongsCanReferenceOneAlbum);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
