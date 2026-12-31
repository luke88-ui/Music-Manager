#include "application/IdAllocator.h"
#include "domain/ListeningCollection.h"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>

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

    void testIndependentSequencesStartAtOne()
    {
        music::domain::MusicCollection collection;
        music::application::IdAllocator allocator(collection);

        CHECK(allocator.nextId(music::application::EntityIdType::Album) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::Artist) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::Genre) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::MoodTag) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::Song) == 1);

        CHECK(allocator.nextId(music::application::EntityIdType::Album) == 2);
        CHECK(allocator.nextId(music::application::EntityIdType::Artist) == 2);
        CHECK(allocator.nextId(music::application::EntityIdType::Genre) == 2);
        CHECK(allocator.nextId(music::application::EntityIdType::MoodTag) == 2);
        CHECK(allocator.nextId(music::application::EntityIdType::Song) == 2);
    }

    void testSequencesSeedFromExistingMaximumIds()
    {
        music::domain::MusicCollection collection;
        CHECK(collection.addAlbum(music::domain::Album(8, "Album", {}))
            == music::domain::AddAlbumResult::Added);
        CHECK(collection.addArtist(music::domain::Artist(13, "Artist"))
            == music::domain::AddArtistResult::Added);
        CHECK(collection.addGenre(music::domain::Genre(3, "Genre"))
            == music::domain::AddGenreResult::Added);
        CHECK(collection.addMoodTag(music::domain::MoodTag(22, "Mood"))
            == music::domain::AddMoodTagResult::Added);
        CHECK(collection.addSong(music::domain::Song(6, "Song"))
            == music::domain::AddSongResult::Added);

        music::application::IdAllocator allocator(collection);

        CHECK(allocator.nextId(music::application::EntityIdType::Album) == 9);
        CHECK(allocator.nextId(music::application::EntityIdType::Artist) == 14);
        CHECK(allocator.nextId(music::application::EntityIdType::Genre) == 4);
        CHECK(allocator.nextId(music::application::EntityIdType::MoodTag) == 23);
        CHECK(allocator.nextId(music::application::EntityIdType::Song) == 7);
    }

    void testNonpositiveExistingIdsDoNotAffectPositiveSequences()
    {
        music::domain::MusicCollection collection;
        CHECK(collection.addAlbum(music::domain::Album(0, "Zero Album", {}))
            == music::domain::AddAlbumResult::Added);
        CHECK(collection.addArtist(music::domain::Artist(-1, "Negative Artist"))
            == music::domain::AddArtistResult::Added);
        CHECK(collection.addGenre(music::domain::Genre(0, "Zero Genre"))
            == music::domain::AddGenreResult::Added);
        CHECK(collection.addMoodTag(music::domain::MoodTag(-2, "Negative Mood"))
            == music::domain::AddMoodTagResult::Added);
        CHECK(collection.addSong(music::domain::Song(0, "Zero Song"))
            == music::domain::AddSongResult::Added);

        music::application::IdAllocator allocator(collection);

        CHECK(allocator.nextId(music::application::EntityIdType::Album) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::Artist) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::Genre) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::MoodTag) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::Song) == 1);
    }

    void testHistoricalListeningReferencesAreSeeded()
    {
        music::domain::MusicCollection musicCollection;
        CHECK(musicCollection.addAlbum(music::domain::Album(5, "Current Album", {}))
            == music::domain::AddAlbumResult::Added);
        CHECK(musicCollection.addMoodTag(music::domain::MoodTag(10, "Current Mood"))
            == music::domain::AddMoodTagResult::Added);

        music::domain::ListeningCollection listeningCollection;
        CHECK(listeningCollection.addEntry(music::domain::ListeningEntry(
            1,
            100,
            "Removed Album",
            {},
            std::chrono::system_clock::time_point{},
            std::nullopt,
            {200},
            {"Removed Mood"}))
            == music::domain::AddListeningEntryResult::Added);

        music::application::IdAllocator allocator(
            musicCollection,
            listeningCollection);

        CHECK(allocator.nextId(music::application::EntityIdType::Album) == 101);
        CHECK(allocator.nextId(music::application::EntityIdType::MoodTag) == 201);
        CHECK(allocator.nextId(music::application::EntityIdType::Artist) == 1);
    }

    void testDeletedIdsAreNotReused()
    {
        music::domain::MusicCollection collection;
        music::application::IdAllocator allocator(collection);

        const auto firstId =
            allocator.nextId(music::application::EntityIdType::Album);
        CHECK(firstId == 1);
        if (firstId.has_value())
        {
            CHECK(collection.addAlbum(
                music::domain::Album(firstId.value(), "Temporary Album", {}))
                == music::domain::AddAlbumResult::Added);
            CHECK(collection.removeAlbum(firstId.value())
                == music::domain::RemoveAlbumResult::AlbumRemoved);
        }

        CHECK(allocator.nextId(music::application::EntityIdType::Album) == 2);
    }

    void testMaximumIdExhaustionDoesNotOverflowOtherSequences()
    {
        const std::int64_t maximumId =
            std::numeric_limits<std::int64_t>::max();
        music::domain::MusicCollection collection;
        CHECK(collection.addAlbum(
            music::domain::Album(maximumId - 1, "Near Maximum", {}))
            == music::domain::AddAlbumResult::Added);
        CHECK(collection.addArtist(
            music::domain::Artist(maximumId, "Maximum Artist"))
            == music::domain::AddArtistResult::Added);

        music::application::IdAllocator allocator(collection);

        CHECK(allocator.nextId(music::application::EntityIdType::Album)
            == maximumId);
        CHECK(!allocator.nextId(
            music::application::EntityIdType::Album).has_value());
        CHECK(!allocator.nextId(
            music::application::EntityIdType::Artist).has_value());
        CHECK(allocator.nextId(music::application::EntityIdType::Genre) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::MoodTag) == 1);
        CHECK(allocator.nextId(music::application::EntityIdType::Song) == 1);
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
    runTest("independent sequences start at one",
        testIndependentSequencesStartAtOne);
    runTest("sequences seed from existing maximum IDs",
        testSequencesSeedFromExistingMaximumIds);
    runTest("nonpositive IDs do not affect positive sequences",
        testNonpositiveExistingIdsDoNotAffectPositiveSequences);
    runTest("historical listening references are seeded",
        testHistoricalListeningReferencesAreSeeded);
    runTest("deleted IDs are not reused",
        testDeletedIdsAreNotReused);
    runTest("maximum ID exhaustion does not overflow other sequences",
        testMaximumIdExhaustionDoesNotOverflowOtherSequences);

    if (failures != 0)
    {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }

    return 0;
}
