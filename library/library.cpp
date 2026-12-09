#include "library/library.h"

#include <algorithm>
#include <cctype>
#include <system_error>

#include "tagger/tagger.h"

namespace fs = std::filesystem;

namespace {

const char* const supported_extensions[] = {
    ".mp3", ".flac", ".ogg", ".opus", ".m4a", ".mp4",
    ".wav", ".aif", ".aiff", ".wma", ".ape", ".wv",
};

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

}

std::string library::make_key(const fs::path& path) {
    std::error_code ec;
    fs::path absolute = fs::absolute(path, ec);
    if (ec)
        absolute = path;

    std::string key = absolute.lexically_normal().generic_u8string();
#ifdef _WIN32
    key = to_lower(key);
#endif
    return key;
}

bool library::is_supported(const fs::path& path) {
    const std::string ext = to_lower(path.extension().u8string());
    for (const char* supported : supported_extensions)
        if (ext == supported)
            return true;
    return false;
}

bool library::load_file(const fs::path& path) {
    auto t = tagger::read_track(path);
    if (!t)
        return false;

    tracks.insert(make_key(path), *t);
    return true;
}

batch_result library::load_directory(const fs::path& dir, const progress_callback& on_progress) {
    batch_result result;
    std::vector<fs::path> files;

    std::error_code ec;
    fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
    if (ec) {
        result.failed.push_back(dir);
        return result;
    }

    for (const fs::recursive_directory_iterator end; it != end; it.increment(ec)) {
        if (ec)
            break;
        if (it->is_regular_file(ec) && is_supported(it->path()))
            files.push_back(it->path());
    }

    for (std::size_t i = 0; i < files.size(); ++i) {
        if (load_file(files[i]))
            ++result.ok;
        else
            result.failed.push_back(files[i]);

        if (on_progress)
            on_progress(i + 1, files.size());
    }

    return result;
}

track* library::get(const fs::path& path) {
    return tracks.find(make_key(path));
}

const track* library::get(const fs::path& path) const {
    return tracks.find(make_key(path));
}

bool library::set_field(const fs::path& path, track_field f, const std::string& value) {
    track* t = get(path);
    if (!t)
        return false;

    std::string& current = field_value(*t, f);
    if (current != value) {
        current = value;
        t->modified = true;
    }
    return true;
}

bool library::save(const fs::path& path) {
    track* t = get(path);
    if (!t)
        return false;
    if (!t->modified)
        return true;
    return tagger::write_track(*t);
}

batch_result library::save_all() {
    batch_result result;
    tracks.for_each([&](const std::string&, track& t) {
        if (!t.modified)
            return;
        if (tagger::write_track(t))
            ++result.ok;
        else
            result.failed.push_back(t.path);
    });
    return result;
}

bool library::clear_tags(const fs::path& path) {
    track* t = get(path);
    if (!t || !tagger::clear_tags(t->path))
        return false;

    auto reloaded = tagger::read_track(t->path);
    if (reloaded)
        *t = *reloaded;
    return true;
}

bool library::remove(const fs::path& path) {
    return tracks.erase(make_key(path));
}

std::size_t library::modified_count() const {
    std::size_t count = 0;
    for_each([&](const track& t) {
        if (t.modified)
            ++count;
    });
    return count;
}
