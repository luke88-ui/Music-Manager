#include "WishlistCollection.h"

#include <algorithm>
#include <utility>

namespace music::domain
{
    namespace
    {
        bool isAsciiWhitespace(char character)
        {
            return character == ' ' || character == '\t' || character == '\n'
                || character == '\r' || character == '\f' || character == '\v';
        }

        std::string trimWhitespace(const std::string& value)
        {
            std::size_t first = 0;
            while (first < value.size() && isAsciiWhitespace(value[first]))
            {
                ++first;
            }

            std::size_t last = value.size();
            while (last > first && isAsciiWhitespace(value[last - 1]))
            {
                --last;
            }

            return value.substr(first, last - first);
        }

        enum class EntryValidationResult
        {
            Valid,
            EmptyAlbumTitle,
            EmptyArtistName
        };

        EntryValidationResult trimAndValidateEntry(WishlistEntry& entry)
        {
            entry.albumTitle = trimWhitespace(entry.albumTitle);
            if (entry.albumTitle.empty())
            {
                return EntryValidationResult::EmptyAlbumTitle;
            }

            for (std::string& artistName : entry.artistNames)
            {
                artistName = trimWhitespace(artistName);
                if (artistName.empty())
                {
                    return EntryValidationResult::EmptyArtistName;
                }
            }

            return EntryValidationResult::Valid;
        }

    }

    AddWishlistEntryResult WishlistCollection::addEntry(WishlistEntry entry)
    {
        for (const WishlistEntry& existingEntry : entries_)
        {
            if (existingEntry.id == entry.id)
            {
                return AddWishlistEntryResult::DuplicateId;
            }
        }

        switch (trimAndValidateEntry(entry))
        {
        case EntryValidationResult::EmptyAlbumTitle:
            return AddWishlistEntryResult::EmptyAlbumTitle;
        case EntryValidationResult::EmptyArtistName:
            return AddWishlistEntryResult::EmptyArtistName;
        case EntryValidationResult::Valid:
            break;
        }

        entries_.push_back(std::move(entry));
        return AddWishlistEntryResult::Added;
    }

    std::optional<WishlistEntry> WishlistCollection::findEntry(
        std::int64_t entryId) const
    {
        for (const WishlistEntry& entry : entries_)
        {
            if (entry.id == entryId)
            {
                return entry;
            }
        }

        return std::nullopt;
    }

    std::vector<WishlistEntry> WishlistCollection::getAllEntries() const
    {
        return entries_;
    }

    EditWishlistEntryResult WishlistCollection::editEntry(WishlistEntry entry)
    {
        auto existingEntry = std::find_if(
            entries_.begin(),
            entries_.end(),
            [&entry](const WishlistEntry& candidate)
            {
                return candidate.id == entry.id;
            });

        if (existingEntry == entries_.end())
        {
            return EditWishlistEntryResult::WishlistEntryNotFound;
        }

        switch (trimAndValidateEntry(entry))
        {
        case EntryValidationResult::EmptyAlbumTitle:
            return EditWishlistEntryResult::EmptyAlbumTitle;
        case EntryValidationResult::EmptyArtistName:
            return EditWishlistEntryResult::EmptyArtistName;
        case EntryValidationResult::Valid:
            break;
        }

        *existingEntry = std::move(entry);
        return EditWishlistEntryResult::Edited;
    }

    RemoveWishlistEntryResult WishlistCollection::removeEntry(
        std::int64_t entryId)
    {
        auto entry = std::find_if(
            entries_.begin(),
            entries_.end(),
            [entryId](const WishlistEntry& existingEntry)
            {
                return existingEntry.id == entryId;
            });

        if (entry == entries_.end())
        {
            return RemoveWishlistEntryResult::WishlistEntryNotFound;
        }

        entries_.erase(entry);
        return RemoveWishlistEntryResult::Removed;
    }
}
