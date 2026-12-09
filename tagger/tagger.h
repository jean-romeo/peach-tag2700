#pragma once

#include <filesystem>
#include <optional>

#include "tagger/track.h"

namespace tagger {

std::optional<track> read_track(const std::filesystem::path& path);
bool write_track(track& t);
bool clear_tags(const std::filesystem::path& path);

}
