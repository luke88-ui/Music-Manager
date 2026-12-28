#include "domain/ListeningCollection.h"

#include <chrono>
#include <iostream>
#include <utility>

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

	std::chrono::system_clock::time_point listenedAt(int seconds)
	{
		return std::chrono::system_clock::time_point{}
			+ std::chrono::seconds(seconds);
	}

	music::domain::ListeningEntry makeEntry(
		std::int64_t id,
		std::optional<int> rating = std::nullopt,
		std::vector<std::int64_t> moodTagIds = {},
		std::vector<std::string> moodNameSnapshots = {},
		std::string notes = {})
	{
		return music::domain::ListeningEntry(
			id,
			42,
			"Kind of Blue",
			{"Miles Davis"},
			listenedAt(100),
			rating,
			std::move(moodTagIds),
			std::move(moodNameSnapshots),
			std::move(notes));
	}

	void testSuccessfulAdditionAndLookup()
	{
		music::domain::ListeningCollection collection;
		CHECK(collection.addEntry(
			makeEntry(1, 4, {10}, {"Reflective"}, "Evening listen"))
			== music::domain::AddListeningEntryResult::Added);

		const auto entry = collection.findEntry(1);
		CHECK(entry.has_value());
		if (entry.has_value())
		{
			CHECK(entry->id == 1);
			CHECK(entry->albumId == 42);
			CHECK(entry->albumTitleSnapshot == "Kind of Blue");
			CHECK(entry->artistNameSnapshots.size() == 1);
			if (entry->artistNameSnapshots.size() == 1)
			{
				CHECK(entry->artistNameSnapshots[0] == "Miles Davis");
			}
			CHECK(entry->listenedAt == listenedAt(100));
			CHECK(entry->rating == 4);
			CHECK(entry->moodTagIds.size() == 1);
			CHECK(entry->moodNameSnapshots.size() == 1);
			CHECK(entry->notes == "Evening listen");
		}
		CHECK(!collection.findEntry(999).has_value());
	}

	void testDuplicateEntryIdIsRejectedWithoutMutation()
	{
		music::domain::ListeningCollection collection;
		CHECK(collection.addEntry(makeEntry(1, 3))
			== music::domain::AddListeningEntryResult::Added);

		CHECK(collection.addEntry(makeEntry(1, 5))
			== music::domain::AddListeningEntryResult::DuplicateId);

		const auto entries = collection.getAllEntries();
		CHECK(entries.size() == 1);
		const auto original = collection.findEntry(1);
		CHECK(original.has_value());
		if (original.has_value())
		{
			CHECK(original->rating == 3);
		}
	}

	void testRatingValidation()
	{
		music::domain::ListeningCollection collection;

		CHECK(collection.addEntry(makeEntry(1, 1))
			== music::domain::AddListeningEntryResult::Added);
		CHECK(collection.addEntry(makeEntry(2, 5))
			== music::domain::AddListeningEntryResult::Added);
		CHECK(collection.addEntry(makeEntry(3, 0))
			== music::domain::AddListeningEntryResult::InvalidRating);
		CHECK(collection.addEntry(makeEntry(4, 6))
			== music::domain::AddListeningEntryResult::InvalidRating);
		CHECK(collection.getAllEntries().size() == 2);
	}

	void testDuplicateMoodTagIdsAreRejected()
	{
		music::domain::ListeningCollection collection;

		CHECK(collection.addEntry(makeEntry(1, std::nullopt, {10, 10},
			{"Reflective", "Energetic"}))
			== music::domain::AddListeningEntryResult::DuplicateMoodTagId);
		CHECK(collection.getAllEntries().empty());
	}

	void testMoodSnapshotCountMustMatchMoodIds()
	{
		music::domain::ListeningCollection collection;

		CHECK(collection.addEntry(makeEntry(1, std::nullopt, {10, 20},
			{"Reflective"}))
			== music::domain::AddListeningEntryResult::MoodNameSnapshotCountMismatch);
		CHECK(collection.getAllEntries().empty());
	}

	void testMultipleEntriesCanShareAlbumAndTimestamp()
	{
		music::domain::ListeningCollection collection;

		CHECK(collection.addEntry(makeEntry(1, 4))
			== music::domain::AddListeningEntryResult::Added);
		CHECK(collection.addEntry(makeEntry(2, 5))
			== music::domain::AddListeningEntryResult::Added);

		const auto entries = collection.getAllEntries();
		CHECK(entries.size() == 2);
		if (entries.size() == 2)
		{
			CHECK(entries[0].albumId == 42);
			CHECK(entries[1].albumId == 42);
			CHECK(entries[0].listenedAt == entries[1].listenedAt);
		}
	}

	void testEmptyOptionalFieldsAreAccepted()
	{
		music::domain::ListeningCollection collection;

		CHECK(collection.addEntry(makeEntry(1))
			== music::domain::AddListeningEntryResult::Added);

		const auto entry = collection.findEntry(1);
		CHECK(entry.has_value());
		if (entry.has_value())
		{
			CHECK(!entry->rating.has_value());
			CHECK(entry->moodTagIds.empty());
			CHECK(entry->moodNameSnapshots.empty());
			CHECK(entry->notes.empty());
		}
	}

	void testEditUpdatesOnlyMutableFields()
	{
		music::domain::ListeningCollection collection;
		CHECK(collection.addEntry(makeEntry(
			1, 2, {10}, {"Reflective"}, "Original notes"))
			== music::domain::AddListeningEntryResult::Added);

		CHECK(collection.editEntry(
			1, 5, {20, 30}, {"Calm", "Focused"}, "Updated notes")
			== music::domain::EditListeningEntryResult::Edited);

		const auto edited = collection.findEntry(1);
		CHECK(edited.has_value());
		if (edited.has_value())
		{
			CHECK(edited->id == 1);
			CHECK(edited->albumId == 42);
			CHECK(edited->albumTitleSnapshot == "Kind of Blue");
			CHECK(edited->artistNameSnapshots.size() == 1);
			if (edited->artistNameSnapshots.size() == 1)
			{
				CHECK(edited->artistNameSnapshots[0] == "Miles Davis");
			}
			CHECK(edited->listenedAt == listenedAt(100));
			CHECK(edited->rating == 5);
			CHECK(edited->moodTagIds.size() == 2);
			if (edited->moodTagIds.size() == 2)
			{
				CHECK(edited->moodTagIds[0] == 20);
				CHECK(edited->moodTagIds[1] == 30);
			}
			CHECK(edited->moodNameSnapshots.size() == 2);
			if (edited->moodNameSnapshots.size() == 2)
			{
				CHECK(edited->moodNameSnapshots[0] == "Calm");
				CHECK(edited->moodNameSnapshots[1] == "Focused");
			}
			CHECK(edited->notes == "Updated notes");
		}
	}

	void testEditingMissingEntryDoesNotMutateCollection()
	{
		music::domain::ListeningCollection collection;
		CHECK(collection.addEntry(makeEntry(1, 3))
			== music::domain::AddListeningEntryResult::Added);

		CHECK(collection.editEntry(999, 4, {}, {}, "Missing")
			== music::domain::EditListeningEntryResult::ListeningEntryNotFound);
		CHECK(collection.getAllEntries().size() == 1);
		CHECK(collection.findEntry(1).has_value());
		CHECK(!collection.findEntry(999).has_value());
	}

	void testInvalidEditsLeaveOriginalEntryUnchanged()
	{
		music::domain::ListeningCollection collection;
		CHECK(collection.addEntry(makeEntry(
			1, 3, {10}, {"Reflective"}, "Original notes"))
			== music::domain::AddListeningEntryResult::Added);

		CHECK(collection.editEntry(1, 0, {20}, {"Calm"}, "Bad rating")
			== music::domain::EditListeningEntryResult::InvalidRating);
		CHECK(collection.editEntry(1, 4, {20, 20}, {"Calm", "Focused"}, "Duplicate")
			== music::domain::EditListeningEntryResult::DuplicateMoodTagId);
		CHECK(collection.editEntry(1, 4, {20, 30}, {"Calm"}, "Mismatch")
			== music::domain::EditListeningEntryResult::MoodNameSnapshotCountMismatch);

		const auto original = collection.findEntry(1);
		CHECK(original.has_value());
		if (original.has_value())
		{
			CHECK(original->rating == 3);
			CHECK(original->moodTagIds.size() == 1);
			if (original->moodTagIds.size() == 1)
			{
				CHECK(original->moodTagIds[0] == 10);
			}
			CHECK(original->moodNameSnapshots.size() == 1);
			if (original->moodNameSnapshots.size() == 1)
			{
				CHECK(original->moodNameSnapshots[0] == "Reflective");
			}
			CHECK(original->notes == "Original notes");
		}
	}

	void testRemovalPreservesOrderAndOtherEntries()
	{
		music::domain::ListeningCollection collection;
		CHECK(collection.addEntry(makeEntry(1, 2))
			== music::domain::AddListeningEntryResult::Added);
		CHECK(collection.addEntry(makeEntry(2, 4))
			== music::domain::AddListeningEntryResult::Added);
		CHECK(collection.addEntry(makeEntry(3, 5))
			== music::domain::AddListeningEntryResult::Added);

		CHECK(collection.removeEntry(2)
			== music::domain::RemoveListeningEntryResult::Removed);
		CHECK(collection.removeEntry(999)
			== music::domain::RemoveListeningEntryResult::ListeningEntryNotFound);

		const auto remaining = collection.getAllEntries();
		CHECK(remaining.size() == 2);
		if (remaining.size() == 2)
		{
			CHECK(remaining[0].id == 1);
			CHECK(remaining[1].id == 3);
		}
		CHECK(collection.findEntry(1).has_value());
		CHECK(!collection.findEntry(2).has_value());
		CHECK(collection.findEntry(3).has_value());
	}

	void testLookupAndListingReturnCopies()
	{
		music::domain::ListeningCollection collection;
		CHECK(collection.addEntry(makeEntry(
			1, 4, {10}, {"Reflective"}, "Original notes"))
			== music::domain::AddListeningEntryResult::Added);

		auto found = collection.findEntry(1);
		CHECK(found.has_value());
		if (found.has_value())
		{
			found->albumTitleSnapshot = "Changed lookup copy";
			found->notes = "Changed lookup notes";
		}

		auto entries = collection.getAllEntries();
		CHECK(entries.size() == 1);
		if (entries.size() == 1)
		{
			CHECK(entries[0].artistNameSnapshots.size() == 1);
			if (entries[0].artistNameSnapshots.size() == 1)
			{
				entries[0].artistNameSnapshots[0] = "Changed list copy";
			}
			CHECK(entries[0].moodNameSnapshots.size() == 1);
			if (entries[0].moodNameSnapshots.size() == 1)
			{
				entries[0].moodNameSnapshots[0] = "Changed list mood";
			}
		}

		const auto stored = collection.findEntry(1);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->albumTitleSnapshot == "Kind of Blue");
			CHECK(stored->artistNameSnapshots.size() == 1);
			if (stored->artistNameSnapshots.size() == 1)
			{
				CHECK(stored->artistNameSnapshots[0] == "Miles Davis");
			}
			CHECK(stored->moodNameSnapshots.size() == 1);
			if (stored->moodNameSnapshots.size() == 1)
			{
				CHECK(stored->moodNameSnapshots[0] == "Reflective");
			}
			CHECK(stored->notes == "Original notes");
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
	runTest("listening entry successful addition and lookup",
		testSuccessfulAdditionAndLookup);
	runTest("listening duplicate ID rejection preserves collection",
		testDuplicateEntryIdIsRejectedWithoutMutation);
	runTest("listening rating validation", testRatingValidation);
	runTest("listening duplicate MoodTag IDs are rejected",
		testDuplicateMoodTagIdsAreRejected);
	runTest("listening mood snapshot count validation",
		testMoodSnapshotCountMustMatchMoodIds);
	runTest("multiple listening entries can share Album and timestamp",
		testMultipleEntriesCanShareAlbumAndTimestamp);
	runTest("listening entry accepts empty optional fields",
		testEmptyOptionalFieldsAreAccepted);
	runTest("listening edit changes only mutable fields",
		testEditUpdatesOnlyMutableFields);
	runTest("editing missing listening entry preserves collection",
		testEditingMissingEntryDoesNotMutateCollection);
	runTest("invalid listening edits preserve original entry",
		testInvalidEditsLeaveOriginalEntryUnchanged);
	runTest("listening removal preserves remaining entry order",
		testRemovalPreservesOrderAndOtherEntries);
	runTest("listening lookup and listing return copies",
		testLookupAndListingReturnCopies);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
