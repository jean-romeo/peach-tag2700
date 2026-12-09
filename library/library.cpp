#include "library/library.h"

#include <algorithm>
#include <cctype>
#include <system_error>

#include "structures/min_heap.h"
#include "structures/strings.h"
#include "tagger/tagger.h"

namespace fs = std::filesystem;

namespace {

const track_field important_fields[] = {
    track_field::title, track_field::artist, track_field::album,
    track_field::genre, track_field::date,   track_field::track_number,
};

const char* const supported_extensions[] = {
    ".mp3", ".flac", ".ogg", ".opus", ".m4a", ".mp4",
    ".wav", ".aif", ".aiff", ".wma", ".ape", ".wv",
};

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool is_word_char(unsigned char c) {
    return std::isalnum(c) || c >= 0x80;
}

std::vector<std::string> split_words(const std::string& text) {
    std::vector<std::string> result;
    std::string current;
    for (unsigned char c : text) {
        if (is_word_char(c)) {
            current.push_back(static_cast<char>(std::tolower(c)));
        } else if (!current.empty()) {
            result.push_back(current);
            current.clear();
        }
    }
    if (!current.empty())
        result.push_back(current);
    return result;
}

int leading_number(const std::string& s) {
    int value = 0;
    std::size_t i = 0;
    while (i < s.size() && s[i] == ' ')
        ++i;
    for (; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i)
        value = value * 10 + (s[i] - '0');
    return value;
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

int library::year_of(const track& t) {
    if (t.date.size() < 4)
        return 0;
    for (std::size_t i = 0; i < 4; ++i)
        if (t.date[i] < '0' || t.date[i] > '9')
            return 0;
    return leading_number(t.date.substr(0, 4));
}

int library::track_number_of(const track& t) {
    return leading_number(t.track_number);
}

artist_key library::make_artist_key(const track& t, const std::string& key) {
    const std::string& artist = t.album_artist.empty() ? t.artist : t.album_artist;
    return artist_key{artist.empty(), to_lower(artist), to_lower(t.album), track_number_of(t), key};
}

year_key library::make_year_key(const track& t, const std::string& key) {
    return year_key{year_of(t), key};
}

void library::index_add(const track& t, const std::string& key) {
    by_artist.insert(make_artist_key(t, key), key);
    by_year.insert(make_year_key(t, key), key);

    for (const std::string* text : {&t.title, &t.artist, &t.album})
        for (const std::string& w : split_words(*text))
            words.insert(w, key);

    artist_names.insert(to_lower(t.artist), key);
    artist_names.insert(to_lower(t.album_artist), key);
    album_names.insert(to_lower(t.album), key);
    genre_names.insert(to_lower(t.genre), key);
}

void library::index_remove(const track& t, const std::string& key) {
    by_artist.erase(make_artist_key(t, key));
    by_year.erase(make_year_key(t, key));

    for (const std::string* text : {&t.title, &t.artist, &t.album})
        for (const std::string& w : split_words(*text))
            words.erase(w, key);

    artist_names.erase(to_lower(t.artist), key);
    artist_names.erase(to_lower(t.album_artist), key);
    album_names.erase(to_lower(t.album), key);
    genre_names.erase(to_lower(t.genre), key);
}

std::vector<const track*> library::search(const std::string& query) const {
    const std::vector<std::string> terms = split_words(query);
    std::vector<const track*> result;
    if (terms.empty())
        return result;

    hash_table<std::string, std::size_t> matched_terms;
    for (const std::string& term : terms) {
        hash_table<std::string, bool> seen;
        words.for_each_with_prefix(term, [&](const std::string&, const std::vector<std::string>& ids) {
            for (const std::string& id : ids) {
                if (seen.contains(id))
                    continue;
                seen.insert(id, true);
                std::size_t* count = matched_terms.find(id);
                matched_terms.insert(id, count ? *count + 1 : 1);
            }
        });
    }

    by_artist.for_each([&](const artist_key&, const std::string& key) {
        const std::size_t* count = matched_terms.find(key);
        if (count && *count == terms.size())
            result.push_back(tracks.find(key));
    });
    return result;
}

bool library::has_suggestions(track_field f) {
    return f == track_field::artist || f == track_field::album_artist ||
           f == track_field::album || f == track_field::genre;
}

const trie<std::string>* library::names_for(track_field f) const {
    switch (f) {
    case track_field::artist:
    case track_field::album_artist: return &artist_names;
    case track_field::album:        return &album_names;
    case track_field::genre:        return &genre_names;
    default:                        return nullptr;
    }
}

std::vector<name_match> library::suggest(track_field f, const std::string& prefix) const {
    std::vector<name_match> result;
    const trie<std::string>* names = names_for(f);
    if (!names)
        return result;

    names->for_each_with_prefix(to_lower(prefix), [&](const std::string& lowered,
                                                      const std::vector<std::string>& ids) {
        std::string display = lowered;
        for (const std::string& id : ids) {
            const track* t = tracks.find(id);
            const std::string& value = field_value(*t, f);
            if (to_lower(value) == lowered) {
                display = value;
                break;
            }
            if (f == track_field::artist && to_lower(t->album_artist) == lowered) {
                display = t->album_artist;
                break;
            }
        }
        result.push_back(name_match{display, ids.size()});
    });
    return result;
}

bool library::load_file(const fs::path& path) {
    auto t = tagger::read_track(path);
    if (!t)
        return false;

    const std::string key = make_key(path);
    if (const track* old = tracks.find(key))
        index_remove(*old, key);

    tracks.insert(key, *t);
    index_add(*t, key);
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

const track* library::get(const fs::path& path) const {
    return tracks.find(make_key(path));
}

bool library::set_field(const fs::path& path, track_field f, const std::string& value) {
    const std::string key = make_key(path);
    track* t = tracks.find(key);
    if (!t)
        return false;

    std::string& current = field_value(*t, f);
    if (current == value)
        return true;

    index_remove(*t, key);
    current = value;
    t->modified = true;
    index_add(*t, key);
    return true;
}

bool library::save(const fs::path& path) {
    track* t = tracks.find(make_key(path));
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
    const std::string key = make_key(path);
    track* t = tracks.find(key);
    if (!t || !tagger::clear_tags(t->path))
        return false;

    auto reloaded = tagger::read_track(t->path);
    if (reloaded) {
        index_remove(*t, key);
        *t = *reloaded;
        index_add(*t, key);
    }
    return true;
}

bool library::remove(const fs::path& path) {
    const std::string key = make_key(path);
    const track* t = tracks.find(key);
    if (!t)
        return false;

    index_remove(*t, key);
    return tracks.erase(key);
}

std::vector<track_field> library::missing_fields(const track& t) {
    std::vector<track_field> missing;
    for (track_field f : important_fields)
        if (field_value(t, f).empty())
            missing.push_back(f);
    return missing;
}

fix_report library::tracks_to_fix(std::size_t limit) const {
    using priority = std::pair<int, std::size_t>;
    std::vector<min_heap<priority, std::string>::entry> entries;

    std::size_t order = 0;
    by_artist.for_each([&](const artist_key&, const std::string& key) {
        const std::size_t missing = missing_fields(*tracks.find(key)).size();
        if (missing > 0)
            entries.push_back({{-static_cast<int>(missing), order}, key});
        ++order;
    });

    fix_report report;
    report.total = entries.size();

    min_heap<priority, std::string> heap(std::move(entries));
    while (!heap.empty() && report.items.size() < limit) {
        const track* t = tracks.find(heap.pop().value);
        report.items.push_back(fix_item{t, missing_fields(*t)});
    }
    return report;
}

std::vector<const track*> library::find_text(const std::string& text) const {
    std::vector<const track*> result;
    const std::string needle = fold(text);
    if (needle.empty())
        return result;

    const kmp_pattern pattern(needle);
    const track_field searched[] = {
        track_field::title, track_field::artist, track_field::album,
        track_field::album_artist, track_field::genre, track_field::comment,
    };

    by_artist.for_each([&](const artist_key&, const std::string& key) {
        const track* t = tracks.find(key);
        for (track_field f : searched) {
            if (pattern.found_in(fold(field_value(*t, f)))) {
                result.push_back(t);
                return;
            }
        }
    });
    return result;
}

std::vector<similar_pair> library::similar_names(track_field f, double threshold) const {
    const std::vector<name_match> names = suggest(f, "");

    std::vector<std::u32string> normalized;
    for (const name_match& n : names)
        normalized.push_back(to_code_points(normalize(n.name)));

    using priority = std::pair<double, std::size_t>;
    min_heap<priority, similar_pair> ranked;
    std::size_t order = 0;

    for (std::size_t i = 0; i < names.size(); ++i) {
        for (std::size_t j = i + 1; j < names.size(); ++j) {
            const std::u32string& a = normalized[i];
            const std::u32string& b = normalized[j];
            const std::size_t longest = std::max(a.size(), b.size());
            if (longest == 0)
                continue;

            const std::size_t length_gap = a.size() > b.size() ? a.size() - b.size() : b.size() - a.size();
            if (1.0 - static_cast<double>(length_gap) / longest < threshold)
                continue;

            const double score = 1.0 - static_cast<double>(levenshtein(a, b)) / longest;
            if (score >= threshold)
                ranked.push({-score, order++}, similar_pair{names[i], names[j], score});
        }
    }

    std::vector<similar_pair> result;
    while (!ranked.empty())
        result.push_back(ranked.pop().value);
    return result;
}

std::size_t library::rename_value(track_field f, const std::string& from, const std::string& to) {
    const trie<std::string>* names = names_for(f);
    if (!names)
        return 0;

    const std::vector<std::string>* ids = names->find(to_lower(from));
    if (!ids)
        return 0;

    std::vector<fs::path> paths;
    for (const std::string& id : *ids)
        paths.push_back(tracks.find(id)->path);

    std::vector<track_field> fields{f};
    if (f == track_field::artist)
        fields.push_back(track_field::album_artist);

    std::size_t changed = 0;
    for (const fs::path& path : paths) {
        bool any = false;
        for (track_field field : fields) {
            if (to_lower(field_value(*get(path), field)) == to_lower(from)) {
                set_field(path, field, to);
                any = true;
            }
        }
        if (any)
            ++changed;
    }
    return changed;
}

std::optional<track_field> library::field_from_name(const std::string& name) {
    const std::string n = to_lower(name);
    if (n == "title")                             return track_field::title;
    if (n == "artist")                            return track_field::artist;
    if (n == "album")                             return track_field::album;
    if (n == "album_artist" || n == "albumartist") return track_field::album_artist;
    if (n == "genre")                             return track_field::genre;
    if (n == "date" || n == "year")               return track_field::date;
    if (n == "track")                             return track_field::track_number;
    if (n == "disc")                              return track_field::disc_number;
    if (n == "comment")                           return track_field::comment;
    if (n == "isrc")                              return track_field::isrc;
    return std::nullopt;
}

void library::clear() {
    tracks.clear();
    by_artist.clear();
    by_year.clear();
    words.clear();
    artist_names.clear();
    album_names.clear();
    genre_names.clear();
}

std::size_t library::modified_count() const {
    std::size_t count = 0;
    for_each([&](const track& t) {
        if (t.modified)
            ++count;
    });
    return count;
}
