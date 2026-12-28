#include "CatalogService.h"

namespace music::application
{
    CatalogService::CatalogService(domain::MusicCollection& collection)
        : collection_(collection)
    {
    }

    domain::AddAlbumResult CatalogService::addAlbum(domain::Album album)
    {
        return collection_.addAlbum(album);
    }

    std::optional<domain::Album> CatalogService::findAlbum(
        std::int64_t albumId) const
    {
        return collection_.findAlbum(albumId);
    }

    std::vector<domain::Album> CatalogService::getAllAlbums() const
    {
        return collection_.getAllAlbums();
    }

    domain::RemoveAlbumResult CatalogService::removeAlbum(
        std::int64_t albumId)
    {
        return collection_.removeAlbum(albumId);
    }
}
