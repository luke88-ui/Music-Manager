#include "application/ListeningService.h"

#include <chrono>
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

    void addCatalogData(music::domain::MusicCollection& collection)
    {
        CHECK(collection.addArtist(music::domain::Artist(7, "Artist Alpha"))
            == music::domain::AddArtistResult::Added);
        CHECK(collection.addArtist(music::domain::Artist(8, "Artist Beta"))
            == music::domain::AddArtistResult::Added);
        CHECK(collection.addAlbum(
            music::domain::Album(42, "Blue Album", {7, 8}))
            == music::domain::AddAlbumResult::Added);
        CHECK(collection.addMoodTag(music::domain::MoodTag(10, "Dreamy"))
            == music::domain::AddMoodTagResult::Added);
        CHECK(collection.addMoodTag(music::domain::MoodTag(20, "Focused"))
            == music::domain::AddMoodTagResult::Added);
    }

    void testRecordListenWithoutOptionalMetadata()
    {
        music::domain::MusicCollection musicCollection;
        music::domain::ListeningCollection listeningCollection;
        addCatalogData(musicCollection);
        music::application::ListeningService service(
            musicCollection, listeningCollection);

        const auto before = std::chrono::system_clock::now();
        CHECK(service.recordListen(1, 42)
            == music::application::RecordListenResult::Recorded);
        const auto after = std::chrono::system_clock::now();

        const auto entry = service.findEntry(1);
        CHECK(entry.has_value());
        if (entry.has_value())
        {
            CHECK(entry->albumId == 42);
            CHECK(entry->albumTitleSnapshot == "Blue Album");
            CHECK(entry->artistNameSnapshots.size() == 2);
            if (entry->artistNameSnapshots.size() == 2)
            {
                CHECK(entry->artistNameSnapshots[0] == "Artist Alpha");
                CHECK(entry->artistNameSnapshots[1] == "Artist Beta");
            }
            CHECK(entry->listenedAt >= before);
            CHECK(entry->listenedAt <= after);
            CHECK(!entry->rating.has_value());
            CHECK(entry->moodTagIds.empty());
            CHECK(entry->moodNameSnapshots.empty());
            CHECK(entry->notes.empty());
        }
    }

    void testRecordListenWithRatingAndMoodSnapshots()
    {
        music::domain::MusicCollection musicCollection;
        music::domain::ListeningCollection listeningCollection;
        addCatalogData(musicCollection);
        music::application::ListeningService service(
            musicCollection, listeningCollection);

        CHECK(service.recordListen(2, 42, 5, {10, 20}, "Great album")
            == music::application::RecordListenResult::Recorded);

        const auto entry = service.findEntry(2);
        CHECK(entry.has_value());
        if (entry.has_value())
        {
            CHECK(entry->rating == 5);
            CHECK(entry->moodTagIds.size() == 2);
            if (entry->moodTagIds.size() == 2)
            {
                CHECK(entry->moodTagIds[0] == 10);
                CHECK(entry->moodTagIds[1] == 20);
            }
            CHECK(entry->moodNameSnapshots.size() == 2);
            if (entry->moodNameSnapshots.size() == 2)
            {
                CHECK(entry->moodNameSnapshots[0] == "Dreamy");
                CHECK(entry->moodNameSnapshots[1] == "Focused");
            }
            CHECK(entry->notes == "Great album");
        }
    }

    void testRecordingRejectsMissingAlbumAndMoodTag()
    {
        music::domain::MusicCollection musicCollection;
        music::domain::ListeningCollection listeningCollection;
        addCatalogData(musicCollection);
        music::application::ListeningService service(
            musicCollection, listeningCollection);

        CHECK(service.recordListen(1, 999)
            == music::application::RecordListenResult::AlbumNotFound);
        CHECK(service.recordListen(2, 42, std::nullopt, {999})
            == music::application::RecordListenResult::MoodTagNotFound);
        CHECK(service.getAllEntries().empty());
    }

    void testRecordingMapsCollectionValidationResults()
    {
        music::domain::MusicCollection musicCollection;
        music::domain::ListeningCollection listeningCollection;
        addCatalogData(musicCollection);
        music::application::ListeningService service(
            musicCollection, listeningCollection);

        CHECK(service.recordListen(1, 42)
            == music::application::RecordListenResult::Recorded);
        CHECK(service.recordListen(1, 42)
            == music::application::RecordListenResult::DuplicateId);
        CHECK(service.recordListen(2, 42, 0)
            == music::application::RecordListenResult::InvalidRating);
        CHECK(service.recordListen(3, 42, std::nullopt, {10, 10})
            == music::application::RecordListenResult::DuplicateMoodTagId);
        CHECK(service.getAllEntries().size() == 1);
    }

    void testEditRefreshesMoodSnapshotsAndPreservesHistory()
    {
        music::domain::MusicCollection musicCollection;
        music::domain::ListeningCollection listeningCollection;
        addCatalogData(musicCollection);
        music::application::ListeningService service(
            musicCollection, listeningCollection);

        CHECK(service.recordListen(1, 42, 2, {10}, "Original")
            == music::application::RecordListenResult::Recorded);
        const auto original = service.findEntry(1);
        CHECK(original.has_value());
        if (!original.has_value())
        {
            return;
        }

        CHECK(musicCollection.renameMoodTag(10, "Atmospheric")
            == music::domain::RenameMoodTagResult::Renamed);
        CHECK(service.editEntry(1, 4, {10, 20}, "Updated")
            == music::application::EditListeningEntryResult::Edited);

        const auto edited = service.findEntry(1);
        CHECK(edited.has_value());
        if (edited.has_value())
        {
            CHECK(edited->id == original->id);
            CHECK(edited->albumId == original->albumId);
            CHECK(edited->albumTitleSnapshot == original->albumTitleSnapshot);
            CHECK(edited->artistNameSnapshots == original->artistNameSnapshots);
            CHECK(edited->listenedAt == original->listenedAt);
            CHECK(edited->rating == 4);
            CHECK(edited->moodTagIds.size() == 2);
            CHECK(edited->moodNameSnapshots.size() == 2);
            if (edited->moodNameSnapshots.size() == 2)
            {
                CHECK(edited->moodNameSnapshots[0] == "Atmospheric");
                CHECK(edited->moodNameSnapshots[1] == "Focused");
            }
            CHECK(edited->notes == "Updated");
        }
    }

    void testFailedEditsPreserveOriginalEntry()
    {
        music::domain::MusicCollection musicCollection;
        music::domain::ListeningCollection listeningCollection;
        addCatalogData(musicCollection);
        music::application::ListeningService service(
            musicCollection, listeningCollection);

        CHECK(service.recordListen(1, 42, 3, {10}, "Original")
            == music::application::RecordListenResult::Recorded);

        CHECK(service.editEntry(999, 4, {10}, "Missing")
            == music::application::EditListeningEntryResult::ListeningEntryNotFound);
        CHECK(service.editEntry(1, 4, {999}, "Unknown mood")
            == music::application::EditListeningEntryResult::MoodTagNotFound);
        CHECK(service.editEntry(1, 6, {10}, "Invalid rating")
            == music::application::EditListeningEntryResult::InvalidRating);
        CHECK(service.editEntry(1, 4, {10, 10}, "Duplicate moods")
            == music::application::EditListeningEntryResult::DuplicateMoodTagId);

        const auto entry = service.findEntry(1);
        CHECK(entry.has_value());
        if (entry.has_value())
        {
            CHECK(entry->rating == 3);
            CHECK(entry->moodTagIds.size() == 1);
            if (entry->moodTagIds.size() == 1)
            {
                CHECK(entry->moodTagIds[0] == 10);
            }
            CHECK(entry->moodNameSnapshots.size() == 1);
            if (entry->moodNameSnapshots.size() == 1)
            {
                CHECK(entry->moodNameSnapshots[0] == "Dreamy");
            }
            CHECK(entry->notes == "Original");
        }
    }

    void testHistoricalSnapshotsSurviveCatalogChangesAndRemoval()
    {
        music::domain::MusicCollection musicCollection;
        music::domain::ListeningCollection listeningCollection;
        addCatalogData(musicCollection);
        music::application::ListeningService service(
            musicCollection, listeningCollection);

        CHECK(service.recordListen(1, 42, 4, {10, 20}, "Historical")
            == music::application::RecordListenResult::Recorded);

        CHECK(musicCollection.renameArtist(7, "Renamed Artist")
            == music::domain::RenameArtistResult::Renamed);
        CHECK(musicCollection.renameMoodTag(10, "Renamed Mood")
            == music::domain::RenameMoodTagResult::Renamed);
        CHECK(musicCollection.removeMoodTag(20)
            == music::domain::RemoveMoodTagResult::MoodTagRemoved);
        CHECK(musicCollection.removeAlbum(42)
            == music::domain::RemoveAlbumResult::AlbumRemoved);

        const auto entry = service.findEntry(1);
        CHECK(entry.has_value());
        if (entry.has_value())
        {
            CHECK(entry->albumTitleSnapshot == "Blue Album");
            CHECK(entry->artistNameSnapshots.size() == 2);
            if (entry->artistNameSnapshots.size() == 2)
            {
                CHECK(entry->artistNameSnapshots[0] == "Artist Alpha");
                CHECK(entry->artistNameSnapshots[1] == "Artist Beta");
            }
            CHECK(entry->moodNameSnapshots.size() == 2);
            if (entry->moodNameSnapshots.size() == 2)
            {
                CHECK(entry->moodNameSnapshots[0] == "Dreamy");
                CHECK(entry->moodNameSnapshots[1] == "Focused");
            }
        }
    }

    void testFindListRemoveAndCatalogState()
    {
        music::domain::MusicCollection musicCollection;
        music::domain::ListeningCollection listeningCollection;
        addCatalogData(musicCollection);
        music::application::ListeningService service(
            musicCollection, listeningCollection);

        const auto albumsBefore = musicCollection.getAllAlbums().size();
        const auto artistsBefore = musicCollection.getAllArtists().size();
        const auto moodsBefore = musicCollection.getAllMoodTags().size();

        CHECK(service.recordListen(1, 42)
            == music::application::RecordListenResult::Recorded);
        CHECK(service.recordListen(2, 42)
            == music::application::RecordListenResult::Recorded);

        CHECK(service.findEntry(1).has_value());
        CHECK(!service.findEntry(999).has_value());
        const auto entries = service.getAllEntries();
        CHECK(entries.size() == 2);
        if (entries.size() == 2)
        {
            CHECK(entries[0].id == 1);
            CHECK(entries[1].id == 2);
        }

        CHECK(service.removeEntry(1)
            == music::domain::RemoveListeningEntryResult::Removed);
        CHECK(service.removeEntry(999)
            == music::domain::RemoveListeningEntryResult::ListeningEntryNotFound);
        CHECK(!service.findEntry(1).has_value());
        CHECK(service.findEntry(2).has_value());

        CHECK(musicCollection.getAllAlbums().size() == albumsBefore);
        CHECK(musicCollection.getAllArtists().size() == artistsBefore);
        CHECK(musicCollection.getAllMoodTags().size() == moodsBefore);
        CHECK(musicCollection.findAlbum(42).has_value());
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
    runTest("listening service records a bare listen",
        testRecordListenWithoutOptionalMetadata);
    runTest("listening service records rating and MoodTag snapshots",
        testRecordListenWithRatingAndMoodSnapshots);
    runTest("listening service rejects missing Album and MoodTag",
        testRecordingRejectsMissingAlbumAndMoodTag);
    runTest("listening service maps collection validation results",
        testRecordingMapsCollectionValidationResults);
    runTest("listening service edit refreshes MoodTag snapshots",
        testEditRefreshesMoodSnapshotsAndPreservesHistory);
    runTest("listening service failed edits preserve original entry",
        testFailedEditsPreserveOriginalEntry);
    runTest("listening history survives catalog changes and removals",
        testHistoricalSnapshotsSurviveCatalogChangesAndRemoval);
    runTest("listening service delegates find, list, remove without catalog mutation",
        testFindListRemoveAndCatalogState);

    if (failures != 0)
    {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }

    return 0;
}
