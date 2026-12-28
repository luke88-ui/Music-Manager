#include "domain/Album.h"
#include "domain/Artist.h"
#include "domain/ListeningEntry.h"
#include "domain/Song.h"
#include "domain/WishlistEntry.h"

#include <chrono>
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

	void testWishlistEntryRequiredFields()
	{
		const music::domain::WishlistEntry entry(70, "Kind of Blue");

		CHECK(entry.id == 70);
		CHECK(entry.albumTitle == "Kind of Blue");
		CHECK(entry.artistNames.empty());
		CHECK(!entry.releaseYear.has_value());
		CHECK(entry.notes.empty());
	}

	void testWishlistEntryArtistNames()
	{
		const music::domain::WishlistEntry entry(
			71,
			"Album",
			{"First Artist", "Second Artist"});

		CHECK(entry.artistNames.size() == 2);
		if (entry.artistNames.size() == 2)
		{
			CHECK(entry.artistNames[0] == "First Artist");
			CHECK(entry.artistNames[1] == "Second Artist");
		}
	}

	void testWishlistEntryReleaseYearAndNotes()
	{
		const music::domain::WishlistEntry entry(
			72,
			"Album",
			{},
			1971,
			"Listen to this edition");

		CHECK(entry.releaseYear == 1971);
		CHECK(entry.notes == "Listen to this edition");
	}

	void testWishlistEntryWithoutOptionalMetadata()
	{
		const music::domain::WishlistEntry entry(73, "Album");

		CHECK(entry.artistNames.empty());
		CHECK(!entry.releaseYear.has_value());
		CHECK(entry.notes.empty());
	}

	void testListeningEntryRequiredFieldsAndDefaults()
	{
		const auto listenedAt = std::chrono::system_clock::time_point{}
			+ std::chrono::seconds(1234);
		const music::domain::ListeningEntry entry(
			80,
			42,
			"Kind of Blue",
			{"Miles Davis", "Cannonball Adderley"},
			listenedAt);

		CHECK(entry.id == 80);
		CHECK(entry.albumId == 42);
		CHECK(entry.albumTitleSnapshot == "Kind of Blue");
		CHECK(entry.artistNameSnapshots.size() == 2);
		if (entry.artistNameSnapshots.size() == 2)
		{
			CHECK(entry.artistNameSnapshots[0] == "Miles Davis");
			CHECK(entry.artistNameSnapshots[1] == "Cannonball Adderley");
		}
		CHECK(entry.listenedAt == listenedAt);
		CHECK(!entry.rating.has_value());
		CHECK(entry.moodTagIds.empty());
		CHECK(entry.moodNameSnapshots.empty());
		CHECK(entry.notes.empty());
	}

	void testListeningEntryOptionalMetadata()
	{
		const auto listenedAt = std::chrono::system_clock::time_point{}
			+ std::chrono::seconds(5678);
		const music::domain::ListeningEntry entry(
			81,
			43,
			"Blue Train",
			{"John Coltrane"},
			listenedAt,
			5,
			{7, 9},
			{"Reflective", "Focused"},
			"First full listen");

		CHECK(entry.id == 81);
		CHECK(entry.albumId == 43);
		CHECK(entry.albumTitleSnapshot == "Blue Train");
		CHECK(entry.artistNameSnapshots.size() == 1);
		if (entry.artistNameSnapshots.size() == 1)
		{
			CHECK(entry.artistNameSnapshots[0] == "John Coltrane");
		}
		CHECK(entry.listenedAt == listenedAt);
		CHECK(entry.rating == 5);
		CHECK(entry.moodTagIds.size() == 2);
		if (entry.moodTagIds.size() == 2)
		{
			CHECK(entry.moodTagIds[0] == 7);
			CHECK(entry.moodTagIds[1] == 9);
		}
		CHECK(entry.moodNameSnapshots.size() == 2);
		if (entry.moodNameSnapshots.size() == 2)
		{
			CHECK(entry.moodNameSnapshots[0] == "Reflective");
			CHECK(entry.moodNameSnapshots[1] == "Focused");
		}
		CHECK(entry.notes == "First full listen");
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
	runTest("wishlist entry required fields and defaults", testWishlistEntryRequiredFields);
	runTest("wishlist entry artist names", testWishlistEntryArtistNames);
	runTest("wishlist entry release year and notes", testWishlistEntryReleaseYearAndNotes);
	runTest("wishlist entry without optional metadata", testWishlistEntryWithoutOptionalMetadata);
	runTest("listening entry required fields and defaults",
		testListeningEntryRequiredFieldsAndDefaults);
	runTest("listening entry optional metadata",
		testListeningEntryOptionalMetadata);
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
