#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace music::domain
{
    struct MoodTag
    {
        std::int64_t id;
        std::string displayName;

        MoodTag(std::int64_t moodTagId, std::string moodTagDisplayName)
            : id(moodTagId),
              displayName(std::move(moodTagDisplayName))
        {
        }
    };
}
