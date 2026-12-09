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

enum class track_field {
    title,
    artist,
    album,
    album_artist,
    genre,
    date,
    track_number,
    disc_number,
    comment,
    isrc,
};

inline std::string& field_value(track& t, track_field f) {
    switch (f) {
    case track_field::title:        return t.title;
    case track_field::artist:       return t.artist;
    case track_field::album:        return t.album;
    case track_field::album_artist: return t.album_artist;
    case track_field::genre:        return t.genre;
    case track_field::date:         return t.date;
    case track_field::track_number: return t.track_number;
    case track_field::disc_number:  return t.disc_number;
    case track_field::comment:      return t.comment;
    case track_field::isrc:         return t.isrc;
    }
    return t.title;
}

inline const std::string& field_value(const track& t, track_field f) {
    return field_value(const_cast<track&>(t), f);
}
