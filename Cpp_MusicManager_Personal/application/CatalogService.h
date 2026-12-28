#pragma once

#include "domain/MusicCollection.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace music::application
{
    class CatalogService
    {
    public:
        explicit CatalogService(domain::MusicCollection& collection);

        domain::AddAlbumResult addAlbum(domain::Album album);
        std::optional<domain::Album> findAlbum(std::int64_t albumId) const;
        std::vector<domain::Album> getAllAlbums() const;
        domain::RemoveAlbumResult removeAlbum(std::int64_t albumId);

    private:
        domain::MusicCollection& collection_;
    };
}
