#include "application/WishlistService.h"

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

	void testSuccessfulAddition()
	{
		music::domain::WishlistCollection collection;
		music::application::WishlistService service(collection);

		CHECK(service.addEntry(music::domain::WishlistEntry(
			1, "Kind of Blue", {"Miles Davis"}))
			== music::domain::AddWishlistEntryResult::Added);

		const auto stored = collection.findEntry(1);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->albumTitle == "Kind of Blue");
			CHECK(stored->artistNames.size() == 1);
			if (stored->artistNames.size() == 1)
			{
				CHECK(stored->artistNames[0] == "Miles Davis");
			}
		}
	}

	void testRejectedAdditionsPreserveCollection()
	{
		music::domain::WishlistCollection collection;
		music::application::WishlistService service(collection);
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Existing"))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(service.addEntry(
			music::domain::WishlistEntry(1, "Duplicate"))
			== music::domain::AddWishlistEntryResult::DuplicateId);
		CHECK(service.addEntry(
			music::domain::WishlistEntry(2, " \t\n "))
			== music::domain::AddWishlistEntryResult::EmptyAlbumTitle);
		CHECK(service.addEntry(
			music::domain::WishlistEntry(3, "Invalid Artist", {"  "}))
			== music::domain::AddWishlistEntryResult::EmptyArtistName);

		const auto entries = collection.getAllEntries();
		CHECK(entries.size() == 1);
		if (entries.size() == 1)
		{
			CHECK(entries[0].id == 1);
			CHECK(entries[0].albumTitle == "Existing");
		}
		CHECK(!collection.findEntry(2).has_value());
		CHECK(!collection.findEntry(3).has_value());
	}

	void testFindingExistingAndMissingEntries()
	{
		music::domain::WishlistCollection collection;
		music::application::WishlistService service(collection);
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Existing"))
			== music::domain::AddWishlistEntryResult::Added);

		const auto found = service.findEntry(1);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->id == 1);
			CHECK(found->albumTitle == "Existing");
		}
		CHECK(!service.findEntry(999).has_value());
	}

	void testListingMultipleEntries()
	{
		music::domain::WishlistCollection collection;
		music::application::WishlistService service(collection);
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "First"))
			== music::domain::AddWishlistEntryResult::Added);
		CHECK(service.addEntry(
			music::domain::WishlistEntry(2, "Second"))
			== music::domain::AddWishlistEntryResult::Added);

		const auto entries = service.getAllEntries();
		CHECK(entries.size() == 2);
		if (entries.size() == 2)
		{
			CHECK(entries[0].id == 1);
			CHECK(entries[0].albumTitle == "First");
			CHECK(entries[1].id == 2);
			CHECK(entries[1].albumTitle == "Second");
		}
	}

	void testSuccessfulAndFailedEditing()
	{
		music::domain::WishlistCollection collection;
		music::application::WishlistService service(collection);
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(
				1, "Original", {"Original Artist"}, 1970, "Original notes"))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(service.editEntry(music::domain::WishlistEntry(
			1, " Updated ", {" Updated Artist "}, 1980, "Updated notes"))
			== music::domain::EditWishlistEntryResult::Edited);
		CHECK(service.editEntry(music::domain::WishlistEntry(1, " "))
			== music::domain::EditWishlistEntryResult::EmptyAlbumTitle);
		CHECK(service.editEntry(music::domain::WishlistEntry(1, "Invalid", {" "}))
			== music::domain::EditWishlistEntryResult::EmptyArtistName);
		CHECK(service.editEntry(music::domain::WishlistEntry(999, "Missing"))
			== music::domain::EditWishlistEntryResult::WishlistEntryNotFound);

		const auto stored = collection.findEntry(1);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->id == 1);
			CHECK(stored->albumTitle == "Updated");
			CHECK(stored->artistNames.size() == 1);
			if (stored->artistNames.size() == 1)
			{
				CHECK(stored->artistNames[0] == "Updated Artist");
			}
			CHECK(stored->releaseYear == 1980);
			CHECK(stored->notes == "Updated notes");
		}
		CHECK(collection.getAllEntries().size() == 1);
	}

	void testSuccessfulAndUnsuccessfulRemoval()
	{
		music::domain::WishlistCollection collection;
		music::application::WishlistService service(collection);
		CHECK(service.addEntry(
			music::domain::WishlistEntry(1, "Remove"))
			== music::domain::AddWishlistEntryResult::Added);
		CHECK(service.addEntry(
			music::domain::WishlistEntry(2, "Keep"))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(service.removeEntry(1)
			== music::domain::RemoveWishlistEntryResult::Removed);
		CHECK(!collection.findEntry(1).has_value());
		CHECK(collection.findEntry(2).has_value());

		CHECK(service.removeEntry(999)
			== music::domain::RemoveWishlistEntryResult::WishlistEntryNotFound);
		const auto remaining = collection.getAllEntries();
		CHECK(remaining.size() == 1);
		if (remaining.size() == 1)
		{
			CHECK(remaining[0].id == 2);
			CHECK(remaining[0].albumTitle == "Keep");
		}
	}

	void testSharedCollectionState()
	{
		music::domain::WishlistCollection collection;
		music::application::WishlistService service(collection);

		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Added Directly"))
			== music::domain::AddWishlistEntryResult::Added);
		const auto observedByService = service.findEntry(1);
		CHECK(observedByService.has_value());
		if (observedByService.has_value())
		{
			CHECK(observedByService->albumTitle == "Added Directly");
		}

		CHECK(service.addEntry(
			music::domain::WishlistEntry(2, "Added Through Service"))
			== music::domain::AddWishlistEntryResult::Added);
		const auto observedByCollection = collection.findEntry(2);
		CHECK(observedByCollection.has_value());
		if (observedByCollection.has_value())
		{
			CHECK(observedByCollection->albumTitle == "Added Through Service");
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
	runTest("wishlist service successful addition", testSuccessfulAddition);
	runTest("wishlist service rejected additions preserve collection",
		testRejectedAdditionsPreserveCollection);
	runTest("wishlist service finds existing and missing entries",
		testFindingExistingAndMissingEntries);
	runTest("wishlist service lists multiple entries",
		testListingMultipleEntries);
	runTest("wishlist service successful and failed editing",
		testSuccessfulAndFailedEditing);
	runTest("wishlist service successful and unsuccessful removal",
		testSuccessfulAndUnsuccessfulRemoval);
	runTest("wishlist service shares collection state",
		testSharedCollectionState);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
