#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

namespace music::domain
{
	struct Song
	{
		std::int64_t id;
		std::string trackTitle;
		std::optional<int> trackNumber;
		std::optional<std::int64_t> albumId;

		Song(
			std::int64_t songId,
			std::string songTrackTitle,
			std::optional<int> songTrackNumber = std::nullopt,
			std::optional<std::int64_t> songAlbumId = std::nullopt)
			: id(songId),
			  trackTitle(std::move(songTrackTitle)),
			  trackNumber(songTrackNumber),
			  albumId(songAlbumId)
		{
		}
	};
}
