#include "application/CatalogService.h"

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

	void testSuccessfulAlbumAddition()
	{
		music::domain::MusicCollection collection;
		music::application::CatalogService service(collection);

		const music::domain::Album album(10, "Kind of Blue", {});
		CHECK(service.addAlbum(album)
			== music::domain::AddAlbumResult::Added);

		const auto stored = collection.findAlbum(10);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->id == 10);
			CHECK(stored->title == "Kind of Blue");
		}
	}

	void testRejectedAlbumAddition()
	{
		music::domain::MusicCollection collection;
		music::application::CatalogService service(collection);

		const music::domain::Album existingAlbum(10, "Existing", {});
		CHECK(collection.addAlbum(existingAlbum)
			== music::domain::AddAlbumResult::Added);

		music::domain::Album invalidAlbum(20, "Invalid Genre", {});
		invalidAlbum.genreIds = {999};

		CHECK(service.addAlbum(invalidAlbum)
			== music::domain::AddAlbumResult::GenreNotFound);
		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(!collection.findAlbum(20).has_value());
		CHECK(collection.findAlbum(10).has_value());
	}

	void testFindingAlbums()
	{
		music::domain::MusicCollection collection;
		music::application::CatalogService service(collection);
		CHECK(collection.addAlbum(music::domain::Album(10, "Blue Train", {}))
			== music::domain::AddAlbumResult::Added);

		const auto found = service.findAlbum(10);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->id == 10);
			CHECK(found->title == "Blue Train");
		}

		CHECK(!service.findAlbum(999).has_value());
	}

	void testRetrievingAllAlbums()
	{
		music::domain::MusicCollection collection;
		music::application::CatalogService service(collection);
		CHECK(service.addAlbum(music::domain::Album(10, "First Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(service.addAlbum(music::domain::Album(20, "Second Album", {}))
			== music::domain::AddAlbumResult::Added);

		const auto albums = service.getAllAlbums();
		CHECK(albums.size() == 2);
		if (albums.size() == 2)
		{
			CHECK(albums[0].id == 10);
			CHECK(albums[0].title == "First Album");
			CHECK(albums[1].id == 20);
			CHECK(albums[1].title == "Second Album");
		}
	}

	void testRemovingAlbums()
	{
		music::domain::MusicCollection collection;
		music::application::CatalogService service(collection);
		CHECK(service.addAlbum(music::domain::Album(10, "Removed Album", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(service.addAlbum(music::domain::Album(20, "Kept Album", {}))
			== music::domain::AddAlbumResult::Added);

		CHECK(service.removeAlbum(10)
			== music::domain::RemoveAlbumResult::AlbumRemoved);
		CHECK(!collection.findAlbum(10).has_value());
		CHECK(collection.findAlbum(20).has_value());

		const auto beforeMissingRemoval = collection.getAllAlbums();
		CHECK(service.removeAlbum(999)
			== music::domain::RemoveAlbumResult::AlbumNotFound);
		const auto afterMissingRemoval = collection.getAllAlbums();
		CHECK(afterMissingRemoval.size() == beforeMissingRemoval.size());
		CHECK(afterMissingRemoval.size() == 1);
		if (afterMissingRemoval.size() == 1)
		{
			CHECK(afterMissingRemoval[0].id == 20);
		}
	}

	void testSharedCollectionState()
	{
		music::domain::MusicCollection collection;
		music::application::CatalogService service(collection);

		CHECK(collection.addAlbum(music::domain::Album(10, "Added Directly", {}))
			== music::domain::AddAlbumResult::Added);
		const auto observed = service.findAlbum(10);
		CHECK(observed.has_value());
		if (observed.has_value())
		{
			CHECK(observed->title == "Added Directly");
		}

		CHECK(service.addAlbum(music::domain::Album(20, "Added Through Service", {}))
			== music::domain::AddAlbumResult::Added);
		const auto stored = collection.findAlbum(20);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->title == "Added Through Service");
		}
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
	runTest("catalog service successful album addition",
		testSuccessfulAlbumAddition);
	runTest("catalog service rejected album addition",
		testRejectedAlbumAddition);
	runTest("catalog service finding albums",
		testFindingAlbums);
	runTest("catalog service retrieving all albums",
		testRetrievingAllAlbums);
	runTest("catalog service removing albums",
		testRemovingAlbums);
	runTest("catalog service shared collection state",
		testSharedCollectionState);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
