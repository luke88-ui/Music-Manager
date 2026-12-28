#pragma once

#include "domain/WishlistCollection.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace music::application
{
    class WishlistService
    {
    public:
        explicit WishlistService(domain::WishlistCollection& collection);

        domain::AddWishlistEntryResult addEntry(domain::WishlistEntry entry);
        std::optional<domain::WishlistEntry> findEntry(
            std::int64_t entryId) const;
        std::vector<domain::WishlistEntry> getAllEntries() const;
        domain::EditWishlistEntryResult editEntry(domain::WishlistEntry entry);
        domain::RemoveWishlistEntryResult removeEntry(std::int64_t entryId);

    private:
        domain::WishlistCollection& collection_;
    };
}
