#include "application/DiscoveryService.h"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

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

	void addAlbum(
		music::domain::MusicCollection& collection,
		std::int64_t albumId,
		const std::string& title,
		std::vector<std::int64_t> moodTagIds)
	{
		music::domain::Album album(albumId, title, {});
		album.moodTagIds = std::move(moodTagIds);
		CHECK(collection.addAlbum(std::move(album))
			== music::domain::AddAlbumResult::Added);
	}

	void populateCollection(music::domain::MusicCollection& collection)
	{
		CHECK(collection.addMoodTag(music::domain::MoodTag(10, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(20, "Focused"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(30, "Energetic"))
			== music::domain::AddMoodTagResult::Added);

		addAlbum(collection, 101, "First", {10});
		addAlbum(collection, 102, "Second", {10, 20});
		addAlbum(collection, 103, "Third", {20});
		addAlbum(collection, 104, "Unassociated", {});
	}

	std::chrono::system_clock::time_point listenedAt(int seconds)
	{
		return std::chrono::system_clock::time_point{}
			+ std::chrono::seconds(seconds);
	}

	void addListen(
		music::domain::ListeningCollection& collection,
		std::int64_t entryId,
		std::int64_t albumId,
		std::chrono::system_clock::time_point timestamp)
	{
		CHECK(collection.addEntry(music::domain::ListeningEntry(
			entryId,
			albumId,
			"Album snapshot",
			{},
			timestamp))
			== music::domain::AddListeningEntryResult::Added);
	}

	void testEmptySelectionIsRejected()
	{
		music::domain::MusicCollection collection;
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto result = service.discoverByMood({});
		CHECK(result.status
			== music::application::MoodDiscoveryStatus::NoMoodTagsSelected);
		CHECK(result.matches.empty());
		CHECK(!result.unknownMoodTagId.has_value());
	}

	void testUnknownMoodTagIsReported()
	{
		music::domain::MusicCollection collection;
		populateCollection(collection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto result = service.discoverByMood({10, 999});
		CHECK(result.status
			== music::application::MoodDiscoveryStatus::MoodTagNotFound);
		CHECK(result.matches.empty());
		CHECK(result.unknownMoodTagId == 999);
	}

	void testSingleMoodReturnsOnlyAssociatedAlbums()
	{
		music::domain::MusicCollection collection;
		populateCollection(collection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto result = service.discoverByMood({10});
		CHECK(result.status
			== music::application::MoodDiscoveryStatus::Success);
		CHECK(!result.unknownMoodTagId.has_value());
		CHECK(result.matches.size() == 2);
		if (result.matches.size() == 2)
		{
			CHECK(result.matches[0].album.id == 101);
			CHECK(result.matches[0].matchedMoodTags.size() == 1);
			if (result.matches[0].matchedMoodTags.size() == 1)
			{
				CHECK(result.matches[0].matchedMoodTags[0].id == 10);
				CHECK(result.matches[0].matchedMoodTags[0].displayName == "Dreamy");
			}

			CHECK(result.matches[1].album.id == 102);
			CHECK(result.matches[1].matchedMoodTags.size() == 1);
			if (result.matches[1].matchedMoodTags.size() == 1)
			{
				CHECK(result.matches[1].matchedMoodTags[0].id == 10);
			}
		}
	}

	void testMultipleMoodsUseAnyMatchAndPreserveOrder()
	{
		music::domain::MusicCollection collection;
		populateCollection(collection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto result = service.discoverByMood({20, 10});
		CHECK(result.status
			== music::application::MoodDiscoveryStatus::Success);
		CHECK(result.matches.size() == 3);
		if (result.matches.size() == 3)
		{
			CHECK(result.matches[0].album.id == 101);
			CHECK(result.matches[0].matchedMoodTags.size() == 1);
			if (result.matches[0].matchedMoodTags.size() == 1)
			{
				CHECK(result.matches[0].matchedMoodTags[0].id == 10);
			}

			CHECK(result.matches[1].album.id == 102);
			CHECK(result.matches[1].matchedMoodTags.size() == 2);
			if (result.matches[1].matchedMoodTags.size() == 2)
			{
				CHECK(result.matches[1].matchedMoodTags[0].id == 20);
				CHECK(result.matches[1].matchedMoodTags[1].id == 10);
			}

			CHECK(result.matches[2].album.id == 103);
			CHECK(result.matches[2].matchedMoodTags.size() == 1);
			if (result.matches[2].matchedMoodTags.size() == 1)
			{
				CHECK(result.matches[2].matchedMoodTags[0].id == 20);
			}
		}
	}

	void testValidMoodWithoutMatchesSucceedsWithEmptyResults()
	{
		music::domain::MusicCollection collection;
		populateCollection(collection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto result = service.discoverByMood({30});
		CHECK(result.status
			== music::application::MoodDiscoveryStatus::Success);
		CHECK(result.matches.empty());
		CHECK(!result.unknownMoodTagId.has_value());
	}

	void testDuplicateSelectionDoesNotDuplicateMatchedMoods()
	{
		music::domain::MusicCollection collection;
		populateCollection(collection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto result = service.discoverByMood({10, 10, 20, 10});
		CHECK(result.status
			== music::application::MoodDiscoveryStatus::Success);
		CHECK(result.matches.size() == 3);
		if (result.matches.size() == 3)
		{
			CHECK(result.matches[1].album.id == 102);
			CHECK(result.matches[1].matchedMoodTags.size() == 2);
			if (result.matches[1].matchedMoodTags.size() == 2)
			{
				CHECK(result.matches[1].matchedMoodTags[0].id == 10);
				CHECK(result.matches[1].matchedMoodTags[1].id == 20);
			}
		}
	}

	void testDiscoveryDoesNotMutateCatalog()
	{
		music::domain::MusicCollection collection;
		populateCollection(collection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto albumsBefore = collection.getAllAlbums();
		const auto moodTagsBefore = collection.getAllMoodTags();
		auto result = service.discoverByMood({10, 20});

		CHECK(result.status
			== music::application::MoodDiscoveryStatus::Success);
		CHECK(!result.matches.empty());
		if (!result.matches.empty()
			&& !result.matches[0].matchedMoodTags.empty())
		{
			result.matches[0].album.title = "Changed result copy";
			result.matches[0].album.moodTagIds.clear();
			result.matches[0].matchedMoodTags[0].displayName = "Changed copy";
		}

		const auto albumsAfter = collection.getAllAlbums();
		const auto moodTagsAfter = collection.getAllMoodTags();
		CHECK(albumsAfter.size() == albumsBefore.size());
		CHECK(moodTagsAfter.size() == moodTagsBefore.size());
		if (albumsAfter.size() == albumsBefore.size())
		{
			for (std::size_t i = 0; i < albumsAfter.size(); ++i)
			{
				CHECK(albumsAfter[i].id == albumsBefore[i].id);
				CHECK(albumsAfter[i].title == albumsBefore[i].title);
				CHECK(albumsAfter[i].moodTagIds == albumsBefore[i].moodTagIds);
			}
		}
		if (moodTagsAfter.size() == moodTagsBefore.size())
		{
			for (std::size_t i = 0; i < moodTagsAfter.size(); ++i)
			{
				CHECK(moodTagsAfter[i].id == moodTagsBefore[i].id);
				CHECK(moodTagsAfter[i].displayName
					== moodTagsBefore[i].displayName);
			}
		}
	}

	void testAlbumRouletteRejectsEmptyCatalog()
	{
		music::domain::MusicCollection collection;
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto result = service.spinAlbumRoulette();
		CHECK(result.status
			== music::application::AlbumRouletteStatus::NoAlbumsAvailable);
		CHECK(!result.album.has_value());
	}

	void testAlbumRouletteReturnsOneAlbumFromCatalog()
	{
		music::domain::MusicCollection collection;
		populateCollection(collection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		const auto catalogAlbums = collection.getAllAlbums();
		const auto result = service.spinAlbumRoulette();
		CHECK(result.status
			== music::application::AlbumRouletteStatus::Selected);
		CHECK(result.album.has_value());
		if (result.album.has_value())
		{
			bool foundInCatalog = false;
			for (const music::domain::Album& catalogAlbum : catalogAlbums)
			{
				if (catalogAlbum.id == result.album->id)
				{
					foundInCatalog = true;
					CHECK(result.album->title == catalogAlbum.title);
					CHECK(result.album->artistIds == catalogAlbum.artistIds);
					CHECK(result.album->releaseYear == catalogAlbum.releaseYear);
					CHECK(result.album->genreIds == catalogAlbum.genreIds);
					CHECK(result.album->moodTagIds == catalogAlbum.moodTagIds);
					break;
				}
			}
			CHECK(foundInCatalog);
		}
	}

	void testAlbumRouletteAllowsRepeatedSelection()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addMoodTag(music::domain::MoodTag(10, "Dreamy"))
			== music::domain::AddMoodTagResult::Added);
		addAlbum(collection, 201, "Only Album", {10});
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);

		for (int spin = 0; spin < 10; ++spin)
		{
			const auto result = service.spinAlbumRoulette();
			CHECK(result.status
				== music::application::AlbumRouletteStatus::Selected);
			CHECK(result.album.has_value());
			if (result.album.has_value())
			{
				CHECK(result.album->id == 201);
				CHECK(result.album->title == "Only Album");
				CHECK(result.album->moodTagIds.size() == 1);
				if (result.album->moodTagIds.size() == 1)
				{
					CHECK(result.album->moodTagIds[0] == 10);
				}
			}
		}
	}

	void testAlbumRouletteDoesNotMutateCatalog()
	{
		music::domain::MusicCollection collection;
		populateCollection(collection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			collection, listeningCollection);
		const auto albumsBefore = collection.getAllAlbums();

		for (int spin = 0; spin < 20; ++spin)
		{
			const auto result = service.spinAlbumRoulette();
			CHECK(result.status
				== music::application::AlbumRouletteStatus::Selected);
			CHECK(result.album.has_value());
		}

		const auto albumsAfter = collection.getAllAlbums();
		CHECK(albumsAfter.size() == albumsBefore.size());
		if (albumsAfter.size() == albumsBefore.size())
		{
			for (std::size_t i = 0; i < albumsAfter.size(); ++i)
			{
				CHECK(albumsAfter[i].id == albumsBefore[i].id);
				CHECK(albumsAfter[i].title == albumsBefore[i].title);
				CHECK(albumsAfter[i].artistIds == albumsBefore[i].artistIds);
				CHECK(albumsAfter[i].genreIds == albumsBefore[i].genreIds);
				CHECK(albumsAfter[i].moodTagIds == albumsBefore[i].moodTagIds);
			}
		}
	}

	void testForgottenGemsEmptyCrateExcludesJournalOnlyAlbums()
	{
		music::domain::MusicCollection musicCollection;
		music::domain::ListeningCollection listeningCollection;
		addListen(listeningCollection, 1, 999, listenedAt(700));
		music::application::DiscoveryService service(
			musicCollection, listeningCollection);

		const auto result = service.discoverForgottenGems(
			std::chrono::seconds(100), listenedAt(1000));
		CHECK(result.status
			== music::application::ForgottenGemsStatus::Success);
		CHECK(result.albums.empty());
	}

	void testForgottenGemsEmptyJournalReturnsSuccess()
	{
		music::domain::MusicCollection musicCollection;
		populateCollection(musicCollection);
		music::domain::ListeningCollection listeningCollection;
		music::application::DiscoveryService service(
			musicCollection, listeningCollection);

		const auto result = service.discoverForgottenGems(
			std::chrono::seconds(100), listenedAt(1000));
		CHECK(result.status
			== music::application::ForgottenGemsStatus::Success);
		CHECK(result.albums.empty());
	}

	void testForgottenGemsUsesLatestListenAndPreservesCatalogOrder()
	{
		music::domain::MusicCollection musicCollection;
		populateCollection(musicCollection);
		music::domain::ListeningCollection listeningCollection;
		addListen(listeningCollection, 1, 103, listenedAt(600));
		addListen(listeningCollection, 2, 101, listenedAt(700));
		addListen(listeningCollection, 3, 102, listenedAt(600));
		addListen(listeningCollection, 4, 101, listenedAt(950));
		addListen(listeningCollection, 5, 102, listenedAt(850));
		addListen(listeningCollection, 6, 999, listenedAt(500));
		music::application::DiscoveryService service(
			musicCollection, listeningCollection);

		const auto entries = listeningCollection.getAllEntries();
		CHECK(entries.size() == 6);
		if (entries.size() == 6)
		{
			CHECK(entries[1].albumId == 101);
			CHECK(entries[1].listenedAt == listenedAt(700));
			CHECK(entries[3].albumId == 101);
			CHECK(entries[3].listenedAt == listenedAt(950));
			CHECK(entries[4].albumId == 102);
			CHECK(entries[4].listenedAt == listenedAt(850));
		}

		const auto result = service.discoverForgottenGems(
			std::chrono::seconds(100), listenedAt(1000));
		CHECK(result.status
			== music::application::ForgottenGemsStatus::Success);
		CHECK(result.albums.size() == 2);
		if (result.albums.size() == 2)
		{
			CHECK(result.albums[0].id == 102);
			CHECK(result.albums[0].moodTagIds.size() == 2);
			CHECK(result.albums[1].id == 103);
			CHECK(result.albums[1].moodTagIds.size() == 1);
		}
	}

	void testForgottenGemsAcceptsBareListeningEntry()
	{
		music::domain::MusicCollection musicCollection;
		addAlbum(musicCollection, 501, "Bare Listen", {});
		music::domain::ListeningCollection listeningCollection;
		addListen(listeningCollection, 1, 501, listenedAt(800));
		music::application::DiscoveryService service(
			musicCollection, listeningCollection);

		const auto entry = listeningCollection.findEntry(1);
		CHECK(entry.has_value());
		if (entry.has_value())
		{
			CHECK(!entry->rating.has_value());
			CHECK(entry->moodTagIds.empty());
			CHECK(entry->moodNameSnapshots.empty());
			CHECK(entry->notes.empty());
			CHECK(entry->listenedAt == listenedAt(800));
		}

		const auto result = service.discoverForgottenGems(
			std::chrono::seconds(100), listenedAt(1000));
		CHECK(result.status
			== music::application::ForgottenGemsStatus::Success);
		CHECK(result.albums.size() == 1);
		if (result.albums.size() == 1)
		{
			CHECK(result.albums[0].id == 501);
		}
	}

	void testForgottenGemsCutoffIsStrict()
	{
		music::domain::MusicCollection musicCollection;
		addAlbum(musicCollection, 601, "At Cutoff", {});
		music::domain::ListeningCollection listeningCollection;
		addListen(listeningCollection, 1, 601, listenedAt(900));
		music::application::DiscoveryService service(
			musicCollection, listeningCollection);

		const auto result = service.discoverForgottenGems(
			std::chrono::seconds(100), listenedAt(1000));
		CHECK(result.status
			== music::application::ForgottenGemsStatus::Success);
		CHECK(result.albums.empty());
	}

	void testForgottenGemsAcceptsZeroThreshold()
	{
		music::domain::MusicCollection musicCollection;
		addAlbum(musicCollection, 701, "Before As Of", {});
		addAlbum(musicCollection, 702, "At As Of", {});
		music::domain::ListeningCollection listeningCollection;
		addListen(listeningCollection, 1, 701, listenedAt(999));
		addListen(listeningCollection, 2, 702, listenedAt(1000));
		music::application::DiscoveryService service(
			musicCollection, listeningCollection);

		const auto result = service.discoverForgottenGems(
			std::chrono::system_clock::duration::zero(),
			listenedAt(1000));
		CHECK(result.status
			== music::application::ForgottenGemsStatus::Success);
		CHECK(result.albums.size() == 1);
		if (result.albums.size() == 1)
		{
			CHECK(result.albums[0].id == 701);
		}
	}

	void testForgottenGemsRejectsNegativeThreshold()
	{
		music::domain::MusicCollection musicCollection;
		populateCollection(musicCollection);
		music::domain::ListeningCollection listeningCollection;
		addListen(listeningCollection, 1, 101, listenedAt(700));
		music::application::DiscoveryService service(
			musicCollection, listeningCollection);

		const auto result = service.discoverForgottenGems(
			std::chrono::seconds(-1), listenedAt(1000));
		CHECK(result.status
			== music::application::ForgottenGemsStatus::InvalidThreshold);
		CHECK(result.albums.empty());
	}

	void testForgottenGemsDoesNotMutateCollections()
	{
		music::domain::MusicCollection musicCollection;
		populateCollection(musicCollection);
		music::domain::ListeningCollection listeningCollection;
		addListen(listeningCollection, 1, 102, listenedAt(800));
		addListen(listeningCollection, 2, 102, listenedAt(850));
		const auto albumsBefore = musicCollection.getAllAlbums();
		const auto entriesBefore = listeningCollection.getAllEntries();
		music::application::DiscoveryService service(
			musicCollection, listeningCollection);

		const auto result = service.discoverForgottenGems(
			std::chrono::seconds(100), listenedAt(1000));
		CHECK(result.status
			== music::application::ForgottenGemsStatus::Success);
		CHECK(result.albums.size() == 1);
		if (result.albums.size() == 1)
		{
			CHECK(result.albums[0].id == 102);
		}

		const auto albumsAfter = musicCollection.getAllAlbums();
		const auto entriesAfter = listeningCollection.getAllEntries();
		CHECK(albumsAfter.size() == albumsBefore.size());
		CHECK(entriesAfter.size() == entriesBefore.size());
		if (albumsAfter.size() == albumsBefore.size())
		{
			for (std::size_t i = 0; i < albumsAfter.size(); ++i)
			{
				CHECK(albumsAfter[i].id == albumsBefore[i].id);
				CHECK(albumsAfter[i].title == albumsBefore[i].title);
				CHECK(albumsAfter[i].moodTagIds == albumsBefore[i].moodTagIds);
			}
		}
		if (entriesAfter.size() == entriesBefore.size())
		{
			for (std::size_t i = 0; i < entriesAfter.size(); ++i)
			{
				CHECK(entriesAfter[i].id == entriesBefore[i].id);
				CHECK(entriesAfter[i].albumId == entriesBefore[i].albumId);
				CHECK(entriesAfter[i].listenedAt == entriesBefore[i].listenedAt);
				CHECK(entriesAfter[i].rating == entriesBefore[i].rating);
				CHECK(entriesAfter[i].moodTagIds == entriesBefore[i].moodTagIds);
				CHECK(entriesAfter[i].moodNameSnapshots
					== entriesBefore[i].moodNameSnapshots);
				CHECK(entriesAfter[i].notes == entriesBefore[i].notes);
			}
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
	runTest("empty MoodTag selection is rejected",
		testEmptySelectionIsRejected);
	runTest("unknown MoodTag is reported without partial matches",
		testUnknownMoodTagIsReported);
	runTest("single MoodTag returns only associated Albums",
		testSingleMoodReturnsOnlyAssociatedAlbums);
	runTest("multiple MoodTags use any-match and preserve order",
		testMultipleMoodsUseAnyMatchAndPreserveOrder);
	runTest("valid MoodTag with no matches succeeds",
		testValidMoodWithoutMatchesSucceedsWithEmptyResults);
	runTest("duplicate selected MoodTags do not duplicate match reasons",
		testDuplicateSelectionDoesNotDuplicateMatchedMoods);
	runTest("discovery does not mutate the catalog",
		testDiscoveryDoesNotMutateCatalog);
	runTest("Album Roulette handles an empty catalog",
		testAlbumRouletteRejectsEmptyCatalog);
	runTest("Album Roulette returns one Album from the catalog",
		testAlbumRouletteReturnsOneAlbumFromCatalog);
	runTest("Album Roulette permits repeated selection",
		testAlbumRouletteAllowsRepeatedSelection);
	runTest("Album Roulette does not mutate the catalog",
		testAlbumRouletteDoesNotMutateCatalog);
	runTest("Forgotten Gems excludes journal-only Albums from an empty Crate",
		testForgottenGemsEmptyCrateExcludesJournalOnlyAlbums);
	runTest("Forgotten Gems handles an empty Listening Journal",
		testForgottenGemsEmptyJournalReturnsSuccess);
	runTest("Forgotten Gems uses the latest listen and catalog order",
		testForgottenGemsUsesLatestListenAndPreservesCatalogOrder);
	runTest("Forgotten Gems accepts a bare listening entry",
		testForgottenGemsAcceptsBareListeningEntry);
	runTest("Forgotten Gems requires a timestamp strictly before cutoff",
		testForgottenGemsCutoffIsStrict);
	runTest("Forgotten Gems accepts a zero threshold",
		testForgottenGemsAcceptsZeroThreshold);
	runTest("Forgotten Gems rejects a negative threshold",
		testForgottenGemsRejectsNegativeThreshold);
	runTest("Forgotten Gems does not mutate either collection",
		testForgottenGemsDoesNotMutateCollections);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
