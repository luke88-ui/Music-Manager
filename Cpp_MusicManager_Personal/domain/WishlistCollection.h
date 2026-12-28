#pragma once

#include "WishlistEntry.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace music::domain
{
    enum class AddWishlistEntryResult
    {
        Added,
        DuplicateId,
        EmptyAlbumTitle,
        EmptyArtistName
    };

    enum class EditWishlistEntryResult
    {
        Edited,
        WishlistEntryNotFound,
        EmptyAlbumTitle,
        EmptyArtistName
    };

    enum class RemoveWishlistEntryResult
    {
        Removed,
        WishlistEntryNotFound
    };

    class WishlistCollection
    {
    private:
        std::vector<WishlistEntry> entries_;

    public:
        AddWishlistEntryResult addEntry(WishlistEntry entry);
        std::optional<WishlistEntry> findEntry(std::int64_t entryId) const;
        std::vector<WishlistEntry> getAllEntries() const;
        EditWishlistEntryResult editEntry(WishlistEntry entry);
        RemoveWishlistEntryResult removeEntry(std::int64_t entryId);
    };
}
