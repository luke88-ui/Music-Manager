#include "application/CatalogService.h"
#include "application/IdAllocator.h"

#include <iostream>
#include <limits>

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
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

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
		const music::domain::Album existingAlbum(10, "Existing", {});
		CHECK(collection.addAlbum(existingAlbum)
			== music::domain::AddAlbumResult::Added);

		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		music::domain::Album invalidAlbum(20, "Invalid Genre", {});
		invalidAlbum.genreIds = {999};

		CHECK(service.addAlbum(invalidAlbum)
			== music::domain::AddAlbumResult::GenreNotFound);
		CHECK(collection.getAllAlbums().size() == 1);
		CHECK(!collection.findAlbum(20).has_value());
		CHECK(collection.findAlbum(10).has_value());
	}

	void testEmptyTitleResultPassesThrough()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		CHECK(service.addAlbum(music::domain::Album(10, " \t\n ", {}))
			== music::domain::AddAlbumResult::EmptyTitle);
		CHECK(collection.getAllAlbums().empty());
	}

	void testFindingAlbums()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(10, "Blue Train", {}))
			== music::domain::AddAlbumResult::Added);
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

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
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);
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

	void testAlbumSummariesPreserveAlbumAndAssociationOrdering()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		CHECK(collection.addArtist(music::domain::Artist(1, "First Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Second Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(10, "First Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(20, "Second Genre"))
			== music::domain::AddGenreResult::Added);

		music::domain::Album firstAlbum(
			30,
			"First Added Album",
			{2, 1},
			1984);
		firstAlbum.genreIds = {20, 10};
		CHECK(service.addAlbum(firstAlbum)
			== music::domain::AddAlbumResult::Added);

		CHECK(service.addAlbum(music::domain::Album(
			10,
			"Album Without Associations or Year",
			{}))
			== music::domain::AddAlbumResult::Added);

		CHECK(service.addAlbum(music::domain::Album(
			20,
			"Album Without Genres",
			{1},
			2001))
			== music::domain::AddAlbumResult::Added);

		const std::vector<music::application::AlbumSummary> summaries =
			service.getAlbumSummaries();
		CHECK(summaries.size() == 3);
		if (summaries.size() != 3)
		{
			return;
		}

		CHECK(summaries[0].id == 30);
		CHECK(summaries[0].title == "First Added Album");
		CHECK(summaries[0].releaseYear == 1984);
		CHECK(summaries[0].artistNames.size() == 2);
		if (summaries[0].artistNames.size() == 2)
		{
			CHECK(summaries[0].artistNames[0] == "Second Artist");
			CHECK(summaries[0].artistNames[1] == "First Artist");
		}
		CHECK(summaries[0].genreNames.size() == 2);
		if (summaries[0].genreNames.size() == 2)
		{
			CHECK(summaries[0].genreNames[0] == "Second Genre");
			CHECK(summaries[0].genreNames[1] == "First Genre");
		}

		CHECK(summaries[1].id == 10);
		CHECK(summaries[1].title == "Album Without Associations or Year");
		CHECK(!summaries[1].releaseYear.has_value());
		CHECK(summaries[1].artistNames.empty());
		CHECK(summaries[1].genreNames.empty());

		CHECK(summaries[2].id == 20);
		CHECK(summaries[2].title == "Album Without Genres");
		CHECK(summaries[2].releaseYear == 2001);
		CHECK(summaries[2].artistNames.size() == 1);
		if (summaries[2].artistNames.size() == 1)
		{
			CHECK(summaries[2].artistNames[0] == "First Artist");
		}
		CHECK(summaries[2].genreNames.empty());
	}

	void testAlbumSummariesForEmptyCatalog()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		CHECK(service.getAlbumSummaries().empty());
	}

	void testAlbumDetailsResolveAssociationsAndPreserveOrder()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		CHECK(collection.addArtist(music::domain::Artist(1, "First Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(2, "Second Artist"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(10, "First Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(20, "Second Genre"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(30, "First Mood"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(40, "Second Mood"))
			== music::domain::AddMoodTagResult::Added);

		music::domain::Album album(
			50,
			"Album Details Test",
			{2, 1},
			1994);
		album.genreIds = {20, 10};
		album.moodTagIds = {40, 30};
		CHECK(service.addAlbum(album) == music::domain::AddAlbumResult::Added);

		const auto details = service.getAlbumDetails(50);
		CHECK(details.has_value());
		if (!details.has_value())
		{
			return;
		}

		CHECK(details->id == 50);
		CHECK(details->title == "Album Details Test");
		CHECK(details->releaseYear == 1994);
		CHECK(details->artistNames.size() == 2);
		if (details->artistNames.size() == 2)
		{
			CHECK(details->artistNames[0] == "Second Artist");
			CHECK(details->artistNames[1] == "First Artist");
		}
		CHECK(details->genreNames.size() == 2);
		if (details->genreNames.size() == 2)
		{
			CHECK(details->genreNames[0] == "Second Genre");
			CHECK(details->genreNames[1] == "First Genre");
		}
		CHECK(details->moodTagNames.size() == 2);
		if (details->moodTagNames.size() == 2)
		{
			CHECK(details->moodTagNames[0] == "Second Mood");
			CHECK(details->moodTagNames[1] == "First Mood");
		}
	}

	void testAlbumDetailsForEmptyAssociationsAndMissingAlbum()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		CHECK(service.addAlbum(music::domain::Album(
			60,
			"Album Without Optional Details",
			{}))
			== music::domain::AddAlbumResult::Added);

		const auto details = service.getAlbumDetails(60);
		CHECK(details.has_value());
		if (details.has_value())
		{
			CHECK(details->id == 60);
			CHECK(details->title == "Album Without Optional Details");
			CHECK(!details->releaseYear.has_value());
			CHECK(details->artistNames.empty());
			CHECK(details->genreNames.empty());
			CHECK(details->moodTagNames.empty());
		}

		CHECK(!service.getAlbumDetails(999).has_value());
	}

	void testRemovingAlbums()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);
		CHECK(service.addAlbum(music::domain::Album(10, "Shared Title", {}))
			== music::domain::AddAlbumResult::Added);
		CHECK(service.addAlbum(music::domain::Album(20, "Shared Title", {}))
			== music::domain::AddAlbumResult::Added);

		CHECK(service.removeAlbum(10)
			== music::domain::RemoveAlbumResult::AlbumRemoved);
		CHECK(!collection.findAlbum(10).has_value());
		const auto sameTitleAlbum = collection.findAlbum(20);
		CHECK(sameTitleAlbum.has_value());
		if (sameTitleAlbum.has_value())
		{
			CHECK(sameTitleAlbum->title == "Shared Title");
		}
		CHECK(service.removeAlbum(10)
			== music::domain::RemoveAlbumResult::AlbumNotFound);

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

	void testRemovingAlbumsDoesNotReuseIds()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		const auto firstAlbum = service.createAlbum("First Album");
		CHECK(firstAlbum.status
			== music::application::CatalogCreationStatus::Created);
		CHECK(firstAlbum.id == 1);
		if (!firstAlbum.id.has_value())
		{
			return;
		}

		CHECK(service.removeAlbum(firstAlbum.id.value())
			== music::domain::RemoveAlbumResult::AlbumRemoved);

		const auto secondAlbum = service.createAlbum("Second Album");
		CHECK(secondAlbum.status
			== music::application::CatalogCreationStatus::Created);
		CHECK(secondAlbum.id == 2);
	}

	void testSharedCollectionState()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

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

	void testIdFreeCatalogEntityCreation()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		const auto artist = service.createArtist("Artist");
		const auto genre = service.createGenre("Genre");
		const auto moodTag = service.createMoodTag("Mood");
		CHECK(artist.status == music::application::CatalogCreationStatus::Created);
		CHECK(artist.id == 1);
		CHECK(artist.domainResult == music::domain::AddArtistResult::Added);
		CHECK(genre.status == music::application::CatalogCreationStatus::Created);
		CHECK(genre.id == 1);
		CHECK(genre.domainResult == music::domain::AddGenreResult::Added);
		CHECK(moodTag.status == music::application::CatalogCreationStatus::Created);
		CHECK(moodTag.id == 1);
		CHECK(moodTag.domainResult == music::domain::AddMoodTagResult::Added);

		const auto album = service.createAlbum(
			"Album",
			{artist.id.value_or(-1)},
			2020,
			{genre.id.value_or(-1)},
			{moodTag.id.value_or(-1)});
		CHECK(album.status == music::application::CatalogCreationStatus::Created);
		CHECK(album.id == 1);
		CHECK(album.domainResult == music::domain::AddAlbumResult::Added);

		const auto song = service.createSong(
			"Song",
			1,
			album.id.value_or(-1));
		CHECK(song.status == music::application::CatalogCreationStatus::Created);
		CHECK(song.id == 1);
		CHECK(song.domainResult == music::domain::AddSongResult::Added);
	}

	void testFailedCreationPreservesDomainResultsAndConsumesIds()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		const auto invalidAlbum = service.createAlbum(
			"Invalid Album",
			{},
			std::nullopt,
			{999});
		CHECK(invalidAlbum.status
			== music::application::CatalogCreationStatus::DomainRejected);
		CHECK(invalidAlbum.domainResult
			== music::domain::AddAlbumResult::GenreNotFound);
		CHECK(!invalidAlbum.id.has_value());

		const auto blankAlbum = service.createAlbum(" \t\n ");
		CHECK(blankAlbum.status
			== music::application::CatalogCreationStatus::DomainRejected);
		CHECK(blankAlbum.domainResult
			== music::domain::AddAlbumResult::EmptyTitle);
		const auto validAlbum = service.createAlbum("Valid Album");
		CHECK(validAlbum.id == 3);

		const auto invalidArtist = service.createArtist(" \t ");
		CHECK(invalidArtist.status
			== music::application::CatalogCreationStatus::DomainRejected);
		CHECK(invalidArtist.domainResult
			== music::domain::AddArtistResult::EmptyName);
		const auto validArtist = service.createArtist("Valid Artist");
		CHECK(validArtist.id == 2);

		CHECK(service.createGenre("Jazz").id == 1);
		const auto duplicateGenre = service.createGenre(" jazz ");
		CHECK(duplicateGenre.status
			== music::application::CatalogCreationStatus::DomainRejected);
		CHECK(duplicateGenre.domainResult
			== music::domain::AddGenreResult::DuplicateName);
		CHECK(service.createGenre("Rock").id == 3);

		CHECK(service.createMoodTag("Calm").id == 1);
		const auto duplicateMoodTag = service.createMoodTag(" calm ");
		CHECK(duplicateMoodTag.status
			== music::application::CatalogCreationStatus::DomainRejected);
		CHECK(duplicateMoodTag.domainResult
			== music::domain::AddMoodTagResult::DuplicateName);
		CHECK(service.createMoodTag("Focused").id == 3);

		const auto invalidSong = service.createSong("Invalid Song", 1, 999);
		CHECK(invalidSong.status
			== music::application::CatalogCreationStatus::DomainRejected);
		CHECK(invalidSong.domainResult
			== music::domain::AddSongResult::AlbumNotFound);
		CHECK(service.createSong("Standalone Song").id == 2);
	}

	void testExplicitAlbumAdditionAdvancesGeneratedSequence()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		CHECK(service.addAlbum(music::domain::Album(50, "Explicit Album", {}))
			== music::domain::AddAlbumResult::Added);
		const auto generatedAlbum = service.createAlbum("Generated Album");

		CHECK(generatedAlbum.status
			== music::application::CatalogCreationStatus::Created);
		CHECK(generatedAlbum.id == 51);
	}

	void testAllocationExhaustionIsExplicit()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addAlbum(music::domain::Album(
			std::numeric_limits<std::int64_t>::max(),
			"Maximum ID Album",
			{}))
			== music::domain::AddAlbumResult::Added);
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		const auto album = service.createAlbum("Cannot Allocate");
		CHECK(album.status
			== music::application::CatalogCreationStatus::IdExhausted);
		CHECK(!album.id.has_value());
		CHECK(!album.domainResult.has_value());

		const auto artist = service.createArtist("Still Available");
		CHECK(artist.status
			== music::application::CatalogCreationStatus::Created);
		CHECK(artist.id == 1);
	}

	void populateAlbumBatchBaseline(music::domain::MusicCollection& collection)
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

		music::domain::Album album(40, "Existing Album", {10}, 2000);
		album.genreIds = {20};
		album.moodTagIds = {30};
		CHECK(collection.addAlbum(album)
			== music::domain::AddAlbumResult::Added);
		CHECK(collection.addSong(music::domain::Song(
			50,
			"Existing Song",
			1,
			40))
			== music::domain::AddSongResult::Added);
	}

	void checkAlbumBatchBaselineUnchanged(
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

	void checkDomainRejectedBatch(
		const music::application::AlbumBatchCreationResult& result,
		music::domain::AddAlbumBatchStatus expectedStatus)
	{
		CHECK(result.status
			== music::application::CatalogCreationStatus::DomainRejected);
		CHECK(!result.id.has_value());
		CHECK(!result.exhaustedEntityType.has_value());
		CHECK(result.domainResult.has_value());
		if (result.domainResult.has_value())
		{
			CHECK(result.domainResult->status == expectedStatus);
		}
	}

	void testCatalogEntityOptionsPreserveIdsNamesAndOrder()
	{
		music::domain::MusicCollection collection;
		CHECK(collection.addArtist(music::domain::Artist(8, "Artist Eight"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addArtist(music::domain::Artist(3, "Artist Three"))
			== music::domain::AddArtistResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(9, "Genre Nine"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addGenre(music::domain::Genre(4, "Genre Four"))
			== music::domain::AddGenreResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(7, "Mood Seven"))
			== music::domain::AddMoodTagResult::Added);
		CHECK(collection.addMoodTag(music::domain::MoodTag(2, "Mood Two"))
			== music::domain::AddMoodTagResult::Added);

		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		const auto artists = service.getArtistOptions();
		CHECK(artists.size() == 2);
		if (artists.size() == 2)
		{
			CHECK(artists[0].id == 8);
			CHECK(artists[0].displayName == "Artist Eight");
			CHECK(artists[1].id == 3);
			CHECK(artists[1].displayName == "Artist Three");
		}

		const auto genres = service.getGenreOptions();
		CHECK(genres.size() == 2);
		if (genres.size() == 2)
		{
			CHECK(genres[0].id == 9);
			CHECK(genres[0].displayName == "Genre Nine");
			CHECK(genres[1].id == 4);
			CHECK(genres[1].displayName == "Genre Four");
		}

		const auto moodTags = service.getMoodTagOptions();
		CHECK(moodTags.size() == 2);
		if (moodTags.size() == 2)
		{
			CHECK(moodTags[0].id == 7);
			CHECK(moodTags[0].displayName == "Mood Seven");
			CHECK(moodTags[1].id == 2);
			CHECK(moodTags[1].displayName == "Mood Two");
		}
	}

	void testCatalogEntityOptionsAreEmptyForEmptyCollection()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		CHECK(service.getArtistOptions().empty());
		CHECK(service.getGenreOptions().empty());
		CHECK(service.getMoodTagOptions().empty());
	}

	void testCreateAlbumWithExistingAssociations()
	{
		music::domain::MusicCollection collection;
		populateAlbumBatchBaseline(collection);
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		music::application::AlbumCreationRequest request;
		request.title = "New Existing-Association Album";
		request.releaseYear = 2025;
		request.artistIds = {10};
		request.genreIds = {20};
		request.moodTagIds = {30};

		const auto result = service.createAlbumWithNewEntities(
			std::move(request));
		CHECK(result.status
			== music::application::CatalogCreationStatus::Created);
		CHECK(result.id == 41);
		CHECK(!result.exhaustedEntityType.has_value());
		CHECK(result.domainResult.has_value());
		if (result.domainResult.has_value())
		{
			CHECK(result.domainResult->status
				== music::domain::AddAlbumBatchStatus::Added);
		}

		const auto stored = collection.findAlbum(41);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->title == "New Existing-Association Album");
			CHECK(stored->releaseYear == 2025);
			CHECK(stored->artistIds == std::vector<std::int64_t>{10});
			CHECK(stored->genreIds == std::vector<std::int64_t>{20});
			CHECK(stored->moodTagIds == std::vector<std::int64_t>{30});
		}
		CHECK(collection.getAllArtists().size() == 1);
		CHECK(collection.getAllGenres().size() == 1);
		CHECK(collection.getAllMoodTags().size() == 1);
	}

	void testCreateAlbumWithNewAndMixedAssociations()
	{
		music::domain::MusicCollection collection;
		populateAlbumBatchBaseline(collection);
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		music::application::AlbumCreationRequest request;
		request.title = " \tMixed Album\n";
		request.artistIds = {10};
		request.genreIds = {20};
		request.moodTagIds = {30};
		request.newArtistNames = {" \tNew Artist \n", "Second New Artist"};
		request.newGenreNames = {" New Genre ", "Second New Genre"};
		request.newMoodTagNames = {" New Mood ", "Second New Mood"};

		const auto result = service.createAlbumWithNewEntities(
			std::move(request));
		CHECK(result.status
			== music::application::CatalogCreationStatus::Created);
		CHECK(result.id == 41);
		CHECK(result.domainResult.has_value());
		if (result.domainResult.has_value())
		{
			CHECK(result.domainResult->status
				== music::domain::AddAlbumBatchStatus::Added);
		}

		const auto stored = collection.findAlbum(41);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->title == "Mixed Album");
			CHECK(stored->artistIds
				== (std::vector<std::int64_t>{10, 11, 12}));
			CHECK(stored->genreIds
				== (std::vector<std::int64_t>{20, 21, 22}));
			CHECK(stored->moodTagIds
				== (std::vector<std::int64_t>{30, 31, 32}));
		}

		const auto artists = service.getArtistOptions();
		CHECK(artists.size() == 3);
		if (artists.size() == 3)
		{
			CHECK(artists[1].id == 11);
			CHECK(artists[1].displayName == "New Artist");
			CHECK(artists[2].id == 12);
			CHECK(artists[2].displayName == "Second New Artist");
		}

		const auto genres = service.getGenreOptions();
		CHECK(genres.size() == 3);
		if (genres.size() == 3)
		{
			CHECK(genres[1].id == 21);
			CHECK(genres[1].displayName == "New Genre");
			CHECK(genres[2].id == 22);
			CHECK(genres[2].displayName == "Second New Genre");
		}

		const auto moodTags = service.getMoodTagOptions();
		CHECK(moodTags.size() == 3);
		if (moodTags.size() == 3)
		{
			CHECK(moodTags[1].id == 31);
			CHECK(moodTags[1].displayName == "New Mood");
			CHECK(moodTags[2].id == 32);
			CHECK(moodTags[2].displayName == "Second New Mood");
		}
	}

	void testCreateAlbumWithOnlyNewEntities()
	{
		music::domain::MusicCollection collection;
		music::application::IdAllocator idAllocator(collection);
		music::application::CatalogService service(collection, idAllocator);

		music::application::AlbumCreationRequest request;
		request.title = "New Entities Album";
		request.newArtistNames = {"Artist One"};
		request.newGenreNames = {"Genre One"};
		request.newMoodTagNames = {"Mood One"};

		const auto result = service.createAlbumWithNewEntities(
			std::move(request));
		CHECK(result.status
			== music::application::CatalogCreationStatus::Created);
		CHECK(result.id == 1);

		const auto stored = collection.findAlbum(1);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->artistIds == std::vector<std::int64_t>{1});
			CHECK(stored->genreIds == std::vector<std::int64_t>{1});
			CHECK(stored->moodTagIds == std::vector<std::int64_t>{1});
		}
		CHECK(service.getArtistOptions().size() == 1);
		CHECK(service.getGenreOptions().size() == 1);
		CHECK(service.getMoodTagOptions().size() == 1);
	}

	void testCreateAlbumWithNewEntitiesRejectsInvalidInputsAtomically()
	{
		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = " \t ";
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {"Staged Genre"};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::AlbumRejected);
			CHECK(result.domainResult->albumResult
				== music::domain::AddAlbumResult::EmptyTitle);
			checkAlbumBatchBaselineUnchanged(collection);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Invalid Artist Batch";
			request.newArtistNames = {" \t "};
			request.newGenreNames = {"Staged Genre"};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::ArtistRejected);
			CHECK(result.domainResult->artistResult
				== music::domain::AddArtistResult::EmptyName);
			checkAlbumBatchBaselineUnchanged(collection);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Invalid Genre Batch";
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {" \t "};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::GenreRejected);
			CHECK(result.domainResult->genreResult
				== music::domain::AddGenreResult::EmptyName);
			checkAlbumBatchBaselineUnchanged(collection);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Invalid Mood Batch";
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {"Staged Genre"};
			request.newMoodTagNames = {" \t "};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::MoodTagRejected);
			CHECK(result.domainResult->moodTagResult
				== music::domain::AddMoodTagResult::EmptyName);
			checkAlbumBatchBaselineUnchanged(collection);
		}
	}

	void testCreateAlbumWithDuplicateNamesAndInvalidAssociationsAtomically()
	{
		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Duplicate Genre Batch";
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {" existing GENRE "};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::GenreRejected);
			CHECK(result.domainResult->genreResult
				== music::domain::AddGenreResult::DuplicateName);
			checkAlbumBatchBaselineUnchanged(collection);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Duplicate Mood Batch";
			request.newArtistNames = {"Staged Artist"};
			request.newMoodTagNames = {" existing MOOD "};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::MoodTagRejected);
			CHECK(result.domainResult->moodTagResult
				== music::domain::AddMoodTagResult::DuplicateName);
			checkAlbumBatchBaselineUnchanged(collection);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Missing Artist Batch";
			request.artistIds = {999};
			request.newGenreNames = {"Staged Genre"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::AlbumRejected);
			CHECK(result.domainResult->albumResult
				== music::domain::AddAlbumResult::ArtistNotFound);
			checkAlbumBatchBaselineUnchanged(collection);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Missing Genre Batch";
			request.artistIds = {10};
			request.genreIds = {999};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::AlbumRejected);
			CHECK(result.domainResult->albumResult
				== music::domain::AddAlbumResult::GenreNotFound);
			checkAlbumBatchBaselineUnchanged(collection);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Missing Mood Batch";
			request.artistIds = {10};
			request.moodTagIds = {999};
			request.newArtistNames = {"Staged Artist"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::AlbumRejected);
			CHECK(result.domainResult->albumResult
				== music::domain::AddAlbumResult::MoodTagNotFound);
			checkAlbumBatchBaselineUnchanged(collection);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);
			music::application::AlbumCreationRequest request;
			request.title = "Duplicate Associations Batch";
			request.artistIds = {10, 10};
			request.genreIds = {20, 20};
			request.moodTagIds = {30, 30};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			checkDomainRejectedBatch(
				result,
				music::domain::AddAlbumBatchStatus::AlbumRejected);
			CHECK(result.domainResult->albumResult
				== music::domain::AddAlbumResult::DuplicateArtistId);
			checkAlbumBatchBaselineUnchanged(collection);
		}
	}

	void testCreateAlbumWithNewEntitiesHandlesAllocationExhaustion()
	{
		const std::int64_t maximumId =
			std::numeric_limits<std::int64_t>::max();

		{
			music::domain::MusicCollection collection;
			CHECK(collection.addArtist(music::domain::Artist(
				maximumId,
				"Maximum Artist"))
				== music::domain::AddArtistResult::Added);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);

			music::application::AlbumCreationRequest request;
			request.title = "Exhausted Artist IDs";
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {"Staged Genre"};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			CHECK(result.status
				== music::application::CatalogCreationStatus::IdExhausted);
			CHECK(result.exhaustedEntityType
				== music::application::EntityIdType::Artist);
			CHECK(!result.id.has_value());
			CHECK(!result.domainResult.has_value());
			CHECK(collection.getAllArtists().size() == 1);
			CHECK(collection.getAllGenres().empty());
			CHECK(collection.getAllMoodTags().empty());
			CHECK(collection.getAllAlbums().empty());
		}

		{
			music::domain::MusicCollection collection;
			CHECK(collection.addGenre(music::domain::Genre(
				maximumId,
				"Maximum Genre"))
				== music::domain::AddGenreResult::Added);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);

			music::application::AlbumCreationRequest request;
			request.title = "Exhausted Genre IDs";
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {"Staged Genre"};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			CHECK(result.status
				== music::application::CatalogCreationStatus::IdExhausted);
			CHECK(result.exhaustedEntityType
				== music::application::EntityIdType::Genre);
			CHECK(collection.getAllArtists().empty());
			CHECK(collection.getAllGenres().size() == 1);
			CHECK(collection.getAllMoodTags().empty());
			CHECK(collection.getAllAlbums().empty());
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Artist) == 2);
		}

		{
			music::domain::MusicCollection collection;
			CHECK(collection.addMoodTag(music::domain::MoodTag(
				maximumId,
				"Maximum Mood"))
				== music::domain::AddMoodTagResult::Added);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);

			music::application::AlbumCreationRequest request;
			request.title = "Exhausted MoodTag IDs";
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {"Staged Genre"};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			CHECK(result.status
				== music::application::CatalogCreationStatus::IdExhausted);
			CHECK(result.exhaustedEntityType
				== music::application::EntityIdType::MoodTag);
			CHECK(collection.getAllArtists().empty());
			CHECK(collection.getAllGenres().empty());
			CHECK(collection.getAllMoodTags().size() == 1);
			CHECK(collection.getAllAlbums().empty());
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Artist) == 2);
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Genre) == 2);
		}

		{
			music::domain::MusicCollection collection;
			CHECK(collection.addAlbum(music::domain::Album(
				maximumId,
				"Maximum Album",
				{}))
				== music::domain::AddAlbumResult::Added);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);

			music::application::AlbumCreationRequest request;
			request.title = "Exhausted Album IDs";
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {"Staged Genre"};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			CHECK(result.status
				== music::application::CatalogCreationStatus::IdExhausted);
			CHECK(result.exhaustedEntityType
				== music::application::EntityIdType::Album);
			CHECK(collection.getAllArtists().empty());
			CHECK(collection.getAllGenres().empty());
			CHECK(collection.getAllMoodTags().empty());
			CHECK(collection.getAllAlbums().size() == 1);
			const auto existing = collection.findAlbum(maximumId);
			CHECK(existing.has_value());
			if (existing.has_value())
			{
				CHECK(existing->title == "Maximum Album");
			}
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Artist) == 2);
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Genre) == 2);
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::MoodTag) == 2);
		}
	}

	void testCreateAlbumPropagatesInvalidReleaseYear()
	{
		{
			music::domain::MusicCollection collection;
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);

			const auto result = service.createAlbum(
				"Invalid Release Year",
				{},
				0);
			CHECK(result.status
				== music::application::CatalogCreationStatus::DomainRejected);
			CHECK(!result.id.has_value());
			CHECK(result.domainResult
				== music::domain::AddAlbumResult::InvalidReleaseYear);
			CHECK(collection.getAllAlbums().empty());
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Album) == 2);
		}

		{
			music::domain::MusicCollection collection;
			populateAlbumBatchBaseline(collection);
			music::application::IdAllocator idAllocator(collection);
			music::application::CatalogService service(collection, idAllocator);

			music::application::AlbumCreationRequest request;
			request.title = "Invalid Batch Release Year";
			request.releaseYear = 10000;
			request.newArtistNames = {"Staged Artist"};
			request.newGenreNames = {"Staged Genre"};
			request.newMoodTagNames = {"Staged Mood"};

			const auto result = service.createAlbumWithNewEntities(
				std::move(request));
			CHECK(result.status
				== music::application::CatalogCreationStatus::DomainRejected);
			CHECK(!result.id.has_value());
			CHECK(result.domainResult.has_value());
			if (result.domainResult.has_value())
			{
				CHECK(result.domainResult->status
					== music::domain::AddAlbumBatchStatus::AlbumRejected);
				CHECK(result.domainResult->albumResult
					== music::domain::AddAlbumResult::InvalidReleaseYear);
			}
			checkAlbumBatchBaselineUnchanged(collection);
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Artist) == 12);
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Genre) == 22);
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::MoodTag) == 32);
			CHECK(idAllocator.nextId(
				music::application::EntityIdType::Album) == 42);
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
	runTest("catalog service passes through empty title result",
		testEmptyTitleResultPassesThrough);
	runTest("catalog service creates catalog entities without IDs",
		testIdFreeCatalogEntityCreation);
	runTest("catalog service preserves validation failures and consumes IDs",
		testFailedCreationPreservesDomainResultsAndConsumesIds);
	runTest("explicit Album addition advances generated ID sequence",
		testExplicitAlbumAdditionAdvancesGeneratedSequence);
	runTest("catalog service reports ID allocation exhaustion",
		testAllocationExhaustionIsExplicit);
	runTest("catalog service finding albums",
		testFindingAlbums);
	runTest("catalog service retrieving all albums",
		testRetrievingAllAlbums);
	runTest("catalog service album summaries preserve ordering and details",
		testAlbumSummariesPreserveAlbumAndAssociationOrdering);
	runTest("catalog service album summaries for an empty catalog",
		testAlbumSummariesForEmptyCatalog);
	runTest("catalog service resolves Album details and preserves associations",
		testAlbumDetailsResolveAssociationsAndPreserveOrder);
	runTest("catalog service Album details handle empty fields and missing IDs",
		testAlbumDetailsForEmptyAssociationsAndMissingAlbum);
	runTest("catalog service removing albums",
		testRemovingAlbums);
	runTest("removing Albums does not reuse allocated IDs",
		testRemovingAlbumsDoesNotReuseIds);
	runTest("catalog service shared collection state",
		testSharedCollectionState);
	runTest("catalog entity options preserve IDs, names, and order",
		testCatalogEntityOptionsPreserveIdsNamesAndOrder);
	runTest("catalog entity options are empty for an empty collection",
		testCatalogEntityOptionsAreEmptyForEmptyCollection);
	runTest("Album creation with existing associations",
		testCreateAlbumWithExistingAssociations);
	runTest("Album creation with new and mixed associations",
		testCreateAlbumWithNewAndMixedAssociations);
	runTest("Album creation with only new entities",
		testCreateAlbumWithOnlyNewEntities);
	runTest("Album batch creation rejects invalid inputs atomically",
		testCreateAlbumWithNewEntitiesRejectsInvalidInputsAtomically);
	runTest("Album batch creation rejects duplicate names and invalid associations",
		testCreateAlbumWithDuplicateNamesAndInvalidAssociationsAtomically);
	runTest("Album batch creation reports allocation exhaustion",
		testCreateAlbumWithNewEntitiesHandlesAllocationExhaustion);
	runTest("Album creation propagates invalid release year",
		testCreateAlbumPropagatesInvalidReleaseYear);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
