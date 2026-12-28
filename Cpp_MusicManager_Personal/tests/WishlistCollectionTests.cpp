#include "domain/WishlistCollection.h"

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
		const music::domain::WishlistEntry entry(
			1, "Kind of Blue", {"Miles Davis"}, 1959, "Explore this album");

		CHECK(collection.addEntry(entry)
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
			CHECK(stored->releaseYear == 1959);
			CHECK(stored->notes == "Explore this album");
		}
	}

	void testDuplicateIdIsRejectedWithoutChangingCollection()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Original"))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Replacement"))
			== music::domain::AddWishlistEntryResult::DuplicateId);

		const auto entries = collection.getAllEntries();
		CHECK(entries.size() == 1);
		const auto original = collection.findEntry(1);
		CHECK(original.has_value());
		if (original.has_value())
		{
			CHECK(original->albumTitle == "Original");
		}
	}

	void testEmptyAlbumTitleIsRejected()
	{
		music::domain::WishlistCollection collection;

		CHECK(collection.addEntry(music::domain::WishlistEntry(1, ""))
			== music::domain::AddWishlistEntryResult::EmptyAlbumTitle);
		CHECK(collection.getAllEntries().empty());
	}

	void testWhitespaceOnlyAlbumTitleIsRejected()
	{
		music::domain::WishlistCollection collection;

		CHECK(collection.addEntry(music::domain::WishlistEntry(1, " \t\n "))
			== music::domain::AddWishlistEntryResult::EmptyAlbumTitle);
		CHECK(collection.getAllEntries().empty());
	}

	void testEmptyArtistNameIsRejected()
	{
		music::domain::WishlistCollection collection;

		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Album", {"Known Artist", ""}))
			== music::domain::AddWishlistEntryResult::EmptyArtistName);
		CHECK(collection.getAllEntries().empty());
	}

	void testWhitespaceOnlyArtistNameIsRejected()
	{
		music::domain::WishlistCollection collection;

		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Album", {" \t\n "}))
			== music::domain::AddWishlistEntryResult::EmptyArtistName);
		CHECK(collection.getAllEntries().empty());
	}

	void testTitleAndArtistNamesAreTrimmed()
	{
		music::domain::WishlistCollection collection;
		const music::domain::WishlistEntry entry(
			1, "  Kind of Blue  ", {"  Miles Davis  ", "\tJohn Coltrane\n"});

		CHECK(collection.addEntry(entry)
			== music::domain::AddWishlistEntryResult::Added);

		const auto stored = collection.findEntry(1);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->albumTitle == "Kind of Blue");
			CHECK(stored->artistNames.size() == 2);
			if (stored->artistNames.size() == 2)
			{
				CHECK(stored->artistNames[0] == "Miles Davis");
				CHECK(stored->artistNames[1] == "John Coltrane");
			}
		}
	}

	void testCapitalizationAndInternalWhitespaceArePreserved()
	{
		music::domain::WishlistCollection collection;
		const music::domain::WishlistEntry entry(
			1, "  KIND  of Blue  ", {"  McDONALD  &  SONS "});

		CHECK(collection.addEntry(entry)
			== music::domain::AddWishlistEntryResult::Added);

		const auto stored = collection.findEntry(1);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->albumTitle == "KIND  of Blue");
			CHECK(stored->artistNames.size() == 1);
			if (stored->artistNames.size() == 1)
			{
				CHECK(stored->artistNames[0] == "McDONALD  &  SONS");
			}
		}
	}

	void testEmptyArtistListIsAccepted()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Artist Unknown"))
			== music::domain::AddWishlistEntryResult::Added);

		const auto stored = collection.findEntry(1);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->artistNames.empty());
		}
	}

	void testDuplicateAlbumTitlesAreAllowed()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Shared Title", {"Artist One"}))
			== music::domain::AddWishlistEntryResult::Added);
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(2, "Shared Title", {"Artist Two"}))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(collection.getAllEntries().size() == 2);
		CHECK(collection.findEntry(1).has_value());
		CHECK(collection.findEntry(2).has_value());
	}

	void testFindingExistingAndMissingEntries()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Album"))
			== music::domain::AddWishlistEntryResult::Added);

		const auto found = collection.findEntry(1);
		CHECK(found.has_value());
		if (found.has_value())
		{
			CHECK(found->id == 1);
			CHECK(found->albumTitle == "Album");
		}
		CHECK(!collection.findEntry(999).has_value());
	}

	void testListingMultipleEntries()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "First"))
			== music::domain::AddWishlistEntryResult::Added);
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(2, "Second"))
			== music::domain::AddWishlistEntryResult::Added);

		const auto entries = collection.getAllEntries();
		CHECK(entries.size() == 2);
		if (entries.size() == 2)
		{
			CHECK(entries[0].id == 1);
			CHECK(entries[0].albumTitle == "First");
			CHECK(entries[1].id == 2);
			CHECK(entries[1].albumTitle == "Second");
		}
	}

	void testLookupAndListingReturnCopies()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Original", {"Original Artist"}))
			== music::domain::AddWishlistEntryResult::Added);

		auto found = collection.findEntry(1);
		CHECK(found.has_value());
		if (found.has_value())
		{
			found->albumTitle = "Changed Lookup Copy";
		}

		auto entries = collection.getAllEntries();
		CHECK(entries.size() == 1);
		if (entries.size() == 1)
		{
			CHECK(entries[0].artistNames.size() == 1);
			if (entries[0].artistNames.size() == 1)
			{
				entries[0].artistNames[0] = "Changed List Copy";
			}
		}

		const auto stored = collection.findEntry(1);
		CHECK(stored.has_value());
		if (stored.has_value())
		{
			CHECK(stored->albumTitle == "Original");
			CHECK(stored->artistNames.size() == 1);
			if (stored->artistNames.size() == 1)
			{
				CHECK(stored->artistNames[0] == "Original Artist");
			}
		}
	}

	void testSuccessfulEditReplacesMetadataAndPreservesId()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Original", {"First Artist"}))
			== music::domain::AddWishlistEntryResult::Added);
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(2, "Unchanged"))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(collection.editEntry(
			music::domain::WishlistEntry(
				1, "  Updated Album  ", {"  Updated Artist  "}, 1990, "Updated"))
			== music::domain::EditWishlistEntryResult::Edited);

		const auto edited = collection.findEntry(1);
		CHECK(edited.has_value());
		if (edited.has_value())
		{
			CHECK(edited->id == 1);
			CHECK(edited->albumTitle == "Updated Album");
			CHECK(edited->artistNames.size() == 1);
			if (edited->artistNames.size() == 1)
			{
				CHECK(edited->artistNames[0] == "Updated Artist");
			}
			CHECK(edited->releaseYear == 1990);
			CHECK(edited->notes == "Updated");
		}

		const auto unchanged = collection.findEntry(2);
		CHECK(unchanged.has_value());
		if (unchanged.has_value())
		{
			CHECK(unchanged->albumTitle == "Unchanged");
		}
	}

	void testEditingNonexistentEntryDoesNotChangeCollection()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Existing"))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(collection.editEntry(
			music::domain::WishlistEntry(999, "Missing"))
			== music::domain::EditWishlistEntryResult::WishlistEntryNotFound);
		CHECK(collection.getAllEntries().size() == 1);
		CHECK(!collection.findEntry(999).has_value());
		CHECK(collection.findEntry(1).has_value());
	}

	void testInvalidEditLeavesOriginalEntryUnchanged()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(
				1, "Original", {"Original Artist"}, 1970, "Original Notes"))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(collection.editEntry(
			music::domain::WishlistEntry(1, " \t "))
			== music::domain::EditWishlistEntryResult::EmptyAlbumTitle);
		CHECK(collection.editEntry(
			music::domain::WishlistEntry(1, "Changed", {" \n\t "}))
			== music::domain::EditWishlistEntryResult::EmptyArtistName);

		const auto original = collection.findEntry(1);
		CHECK(original.has_value());
		if (original.has_value())
		{
			CHECK(original->albumTitle == "Original");
			CHECK(original->artistNames.size() == 1);
			if (original->artistNames.size() == 1)
			{
				CHECK(original->artistNames[0] == "Original Artist");
			}
			CHECK(original->releaseYear == 1970);
			CHECK(original->notes == "Original Notes");
		}
		CHECK(collection.getAllEntries().size() == 1);
	}

	void testRemovalOfExistingAndMissingEntries()
	{
		music::domain::WishlistCollection collection;
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(1, "Remove Me"))
			== music::domain::AddWishlistEntryResult::Added);
		CHECK(collection.addEntry(
			music::domain::WishlistEntry(2, "Keep Me"))
			== music::domain::AddWishlistEntryResult::Added);

		CHECK(collection.removeEntry(1)
			== music::domain::RemoveWishlistEntryResult::Removed);
		CHECK(!collection.findEntry(1).has_value());
		CHECK(collection.findEntry(2).has_value());

		CHECK(collection.removeEntry(999)
			== music::domain::RemoveWishlistEntryResult::WishlistEntryNotFound);
		const auto remaining = collection.getAllEntries();
		CHECK(remaining.size() == 1);
		if (remaining.size() == 1)
		{
			CHECK(remaining[0].id == 2);
			CHECK(remaining[0].albumTitle == "Keep Me");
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
	runTest("wishlist entry successful addition", testSuccessfulAddition);
	runTest("wishlist duplicate ID rejection preserves collection",
		testDuplicateIdIsRejectedWithoutChangingCollection);
	runTest("wishlist rejects empty album title", testEmptyAlbumTitleIsRejected);
	runTest("wishlist rejects whitespace-only album title",
		testWhitespaceOnlyAlbumTitleIsRejected);
	runTest("wishlist rejects empty Artist name", testEmptyArtistNameIsRejected);
	runTest("wishlist rejects whitespace-only Artist name",
		testWhitespaceOnlyArtistNameIsRejected);
	runTest("wishlist trims title and Artist names",
		testTitleAndArtistNamesAreTrimmed);
	runTest("wishlist preserves capitalization and internal whitespace",
		testCapitalizationAndInternalWhitespaceArePreserved);
	runTest("wishlist accepts an empty Artist list",
		testEmptyArtistListIsAccepted);
	runTest("wishlist permits duplicate album titles",
		testDuplicateAlbumTitlesAreAllowed);
	runTest("wishlist finds existing and missing entries",
		testFindingExistingAndMissingEntries);
	runTest("wishlist lists multiple entries", testListingMultipleEntries);
	runTest("wishlist lookup and list return copies",
		testLookupAndListingReturnCopies);
	runTest("wishlist edit replaces metadata and preserves ID",
		testSuccessfulEditReplacesMetadataAndPreservesId);
	runTest("wishlist edit missing entry preserves collection",
		testEditingNonexistentEntryDoesNotChangeCollection);
	runTest("wishlist invalid edit preserves original entry",
		testInvalidEditLeavesOriginalEntryUnchanged);
	runTest("wishlist removal handles existing and missing entries",
		testRemovalOfExistingAndMissingEntries);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
