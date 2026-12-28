#include "WishlistService.h"

namespace music::application
{
    WishlistService::WishlistService(domain::WishlistCollection& collection)
        : collection_(collection)
    {
    }

    domain::AddWishlistEntryResult WishlistService::addEntry(
        domain::WishlistEntry entry)
    {
        return collection_.addEntry(entry);
    }

    std::optional<domain::WishlistEntry> WishlistService::findEntry(
        std::int64_t entryId) const
    {
        return collection_.findEntry(entryId);
    }

    std::vector<domain::WishlistEntry> WishlistService::getAllEntries() const
    {
        return collection_.getAllEntries();
    }

    domain::EditWishlistEntryResult WishlistService::editEntry(
        domain::WishlistEntry entry)
    {
        return collection_.editEntry(entry);
    }

    domain::RemoveWishlistEntryResult WishlistService::removeEntry(
        std::int64_t entryId)
    {
        return collection_.removeEntry(entryId);
    }
}
