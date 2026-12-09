#include "tagger/tagger.h"

#include <fileref.h>
#include <tdebuglistener.h>
#include <tpropertymap.h>

namespace tagger {

namespace {

class silent_listener : public TagLib::DebugListener {
public:
    void printMessage(const TagLib::String&) override {}
};

void silence_taglib() {
    static silent_listener listener;
    static const bool installed = (TagLib::setDebugListener(&listener), true);
    (void)installed;
}

struct field_key {
    const char* key;
    std::string track::*member;
};

const field_key field_keys[] = {
    {"TITLE", &track::title},
    {"ARTIST", &track::artist},
    {"ALBUM", &track::album},
    {"ALBUMARTIST", &track::album_artist},
    {"GENRE", &track::genre},
    {"DATE", &track::date},
    {"TRACKNUMBER", &track::track_number},
    {"DISCNUMBER", &track::disc_number},
    {"COMMENT", &track::comment},
    {"ISRC", &track::isrc},
};

std::string first_value(const TagLib::PropertyMap& props, const char* key) {
    auto it = props.find(key);
    if (it == props.end() || it->second.isEmpty())
        return "";
    return it->second.front().to8Bit(true);
}

}

std::optional<track> read_track(const std::filesystem::path& path) {
    silence_taglib();
    TagLib::FileRef file(path.c_str());
    if (file.isNull())
        return std::nullopt;

    track t;
    t.path = path;

    const TagLib::PropertyMap props = file.properties();
    for (const auto& field : field_keys)
        t.*field.member = first_value(props, field.key);

    if (file.audioProperties())
        t.length_seconds = file.audioProperties()->lengthInSeconds();

    return t;
}

bool write_track(track& t) {
    silence_taglib();
    TagLib::FileRef file(t.path.c_str(), false);
    if (file.isNull())
        return false;

    TagLib::PropertyMap props = file.properties();
    for (const auto& field : field_keys) {
        const std::string& value = t.*field.member;
        if (value == first_value(props, field.key))
            continue;

        if (value.empty())
            props.erase(field.key);
        else
            props.replace(field.key, TagLib::StringList(TagLib::String(value, TagLib::String::UTF8)));
    }

    file.setProperties(props);
    if (!file.save())
        return false;

    t.modified = false;
    return true;
}

bool clear_tags(const std::filesystem::path& path) {
    silence_taglib();
    TagLib::FileRef file(path.c_str(), false);
    if (file.isNull())
        return false;

    file.setProperties(TagLib::PropertyMap());
    return file.save();
}

}
