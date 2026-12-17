#include "List.h"
#include "Song.h"

#include <iostream>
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

	void checkContentsAndLinks(List<Song>& songs, const std::vector<int>& ids)
	{
		CHECK(songs.size() == static_cast<int>(ids.size()));
		CHECK(songs.empty() == ids.empty());

		for (std::size_t index = 0; index < ids.size(); ++index)
		{
			Node<Song>* node = songs.find(Song(ids[index]));
			CHECK(node != nullptr);
			if (node == nullptr)
			{
				continue;
			}

			if (index == 0)
			{
				CHECK(node->prev == nullptr);
			}
			else
			{
				CHECK(node->prev != nullptr);
				if (node->prev != nullptr)
				{
					CHECK(node->prev->data.getID() == ids[index - 1]);
				}
			}

			if (index + 1 == ids.size())
			{
				CHECK(node->next == nullptr);
			}
			else
			{
				CHECK(node->next != nullptr);
				if (node->next != nullptr)
				{
					CHECK(node->next->data.getID() == ids[index + 1]);
				}
			}
		}
	}

	void testInsertFrontAndBack()
	{
		List<Song> songs;
		checkContentsAndLinks(songs, {});

		songs.push_back(Song(20, "Middle", "Artist"));
		checkContentsAndLinks(songs, { 20 });

		songs.push_front(Song(10, "First", "Artist"));
		checkContentsAndLinks(songs, { 10, 20 });

		songs.push_back(Song(30, "Last", "Artist"));
		checkContentsAndLinks(songs, { 10, 20, 30 });
	}

	void testRemoveFront()
	{
		List<Song> songs;
		songs.push_back(Song(10, "First", "Artist"));
		songs.push_back(Song(20, "Middle", "Artist"));
		songs.push_back(Song(30, "Last", "Artist"));

		songs.pop_front();

		CHECK(songs.find(Song(10)) == nullptr);
		checkContentsAndLinks(songs, { 20, 30 });
	}

	void testRemoveBackAndSizeTransitions()
	{
		List<Song> songs;
		checkContentsAndLinks(songs, {});

		songs.push_back(Song(10, "First", "Artist"));
		songs.push_back(Song(20, "Middle", "Artist"));
		songs.push_back(Song(30, "Last", "Artist"));
		checkContentsAndLinks(songs, { 10, 20, 30 });

		songs.pop_back();
		checkContentsAndLinks(songs, { 10, 20 });

		songs.pop_back();
		checkContentsAndLinks(songs, { 10 });

		songs.pop_back();
		checkContentsAndLinks(songs, {});
	}

	void testEraseMiddleAndMissingSong()
	{
		List<Song> songs;
		songs.push_back(Song(10, "First", "Artist"));
		songs.push_back(Song(20, "Middle", "Artist"));
		songs.push_back(Song(30, "Last", "Artist"));

		CHECK(songs.erase(Song(20)));
		CHECK(songs.find(Song(20)) == nullptr);
		checkContentsAndLinks(songs, { 10, 30 });

		CHECK(!songs.erase(Song(99)));
		checkContentsAndLinks(songs, { 10, 30 });
	}

	void testSearchDoesNotModifyPlaylist()
	{
		List<Song> songs;
		songs.push_back(Song(10, "First", "Artist"));
		songs.push_back(Song(20, "Middle", "Artist"));
		songs.push_back(Song(30, "Last", "Artist"));

		CHECK(!songs.entryExist(99));
		checkContentsAndLinks(songs, { 10, 20, 30 });

		CHECK(songs.entryExist(20));
		CHECK(songs.find(Song(20)) != nullptr);
		checkContentsAndLinks(songs, { 10, 20, 30 });
	}

	void testRemoveByID()
	{
		List<Song> songs;
		songs.push_back(Song(10, "First", "Artist"));
		songs.push_back(Song(20, "Middle", "Artist"));
		songs.push_back(Song(30, "Last", "Artist"));

		CHECK(songs.findAndEraseByID(20));
		checkContentsAndLinks(songs, { 10, 30 });

		CHECK(!songs.findAndEraseByID(99));
		checkContentsAndLinks(songs, { 10, 30 });

		CHECK(songs.findAndEraseByID(10));
		checkContentsAndLinks(songs, { 30 });

		CHECK(songs.findAndEraseByID(30));
		checkContentsAndLinks(songs, {});

		songs.push_back(Song(40, "Only", "Artist"));
		checkContentsAndLinks(songs, { 40 });
		CHECK(songs.findAndEraseByID(40));
		checkContentsAndLinks(songs, {});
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
	runTest("insert at front and back", testInsertFrontAndBack);
	runTest("remove from front", testRemoveFront);
	runTest("remove from back and size transitions", testRemoveBackAndSizeTransitions);
	runTest("erase middle and missing song", testEraseMiddleAndMissingSong);
	runTest("search does not modify playlist", testSearchDoesNotModifyPlaylist);
	runTest("remove by ID", testRemoveByID);

	if (failures != 0)
	{
		std::cerr << failures << " check(s) failed\n";
		return 1;
	}

	return 0;
}
