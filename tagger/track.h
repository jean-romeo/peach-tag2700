#pragma once

#include <filesystem>
#include <string>

struct track {
    std::filesystem::path path;

    std::string title;
    std::string artist;
    std::string album;
    std::string album_artist;
    std::string genre;
    std::string date;
    std::string track_number;
    std::string disc_number;
    std::string comment;
    std::string isrc;

    int length_seconds = 0;
    bool modified = false;
};
