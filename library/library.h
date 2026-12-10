#pragma once

#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "structures/avl_tree.h"
#include "structures/graph.h"
#include "structures/hash_table.h"
#include "structures/trie.h"
#include "tagger/track.h"

struct batch_result {
    std::size_t ok = 0;
    std::vector<std::filesystem::path> failed;
};

struct artist_key {
    bool no_artist;
    std::string artist;
    std::string album;
    int track_number;
    std::string path_key;

    bool operator<(const artist_key& other) const {
        return std::tie(no_artist, artist, album, track_number, path_key) <
               std::tie(other.no_artist, other.artist, other.album, other.track_number,
                        other.path_key);
    }
};

struct year_key {
    int year;
    std::string path_key;

    bool operator<(const year_key& other) const {
        return std::tie(year, path_key) < std::tie(other.year, other.path_key);
    }
};

struct name_match {
    std::string name;
    std::size_t count;
};

struct fix_item {
    const track* t;
    std::vector<track_field> missing;
};

struct fix_report {
    std::size_t total = 0;
    std::vector<fix_item> items;
};

struct similar_pair {
    name_match first;
    name_match second;
    double score;
};

struct related_artist {
    std::string name;
    std::size_t distance;
    std::size_t weight;
};

struct graph_stats {
    std::size_t artists = 0;
    std::size_t links = 0;
    std::vector<std::size_t> components;
};

class library {
public:
    using progress_callback = std::function<void(std::size_t current, std::size_t total)>;

    batch_result load_directory(const std::filesystem::path& dir,
                                const progress_callback& on_progress = nullptr);
    bool load_file(const std::filesystem::path& path);

    const track* get(const std::filesystem::path& path) const;

    bool set_field(const std::filesystem::path& path, track_field f, const std::string& value);

    bool save(const std::filesystem::path& path);
    batch_result save_all();

    bool clear_tags(const std::filesystem::path& path);
    bool remove(const std::filesystem::path& path);
    void clear();

    template <typename F>
    void for_each(F f) const {
        tracks.for_each([&](const std::string&, const track& t) { f(t); });
    }

    template <typename F>
    void for_each_sorted(F f) const {
        by_artist.for_each([&](const artist_key&, const std::string& key) {
            f(*tracks.find(key));
        });
    }

    template <typename F>
    void for_each_in_years(int from, int to, F f) const {
        by_year.range(year_key{from, ""}, year_key{to + 1, ""},
                      [&](const year_key&, const std::string& key) { f(*tracks.find(key)); });
    }

    std::vector<const track*> search(const std::string& query) const;
    std::vector<name_match> suggest(track_field f, const std::string& prefix) const;
    static bool has_suggestions(track_field f);

    fix_report tracks_to_fix(std::size_t limit) const;

    std::vector<const track*> find_text(const std::string& text) const;
    std::vector<similar_pair> similar_names(track_field f, double threshold) const;
    std::size_t rename_value(track_field f, const std::string& from, const std::string& to);
    static std::optional<track_field> field_from_name(const std::string& name);

    std::vector<related_artist> related_artists(const std::string& name, std::size_t max_depth) const;
    std::vector<std::string> artist_path(const std::string& from, const std::string& to) const;
    std::vector<std::string> artists_starting_with(const std::string& prefix) const;
    graph_stats artist_graph_stats() const;
    static std::vector<std::string> credited_artists(const track& t);
    static std::vector<track_field> missing_fields(const track& t);

    std::size_t size() const { return tracks.size(); }
    std::size_t modified_count() const;

    static bool is_supported(const std::filesystem::path& path);
    static int year_of(const track& t);
    static int track_number_of(const track& t);

private:
    hash_table<std::string, track> tracks;
    avl_tree<artist_key, std::string> by_artist;
    avl_tree<year_key, std::string> by_year;
    trie<std::string> words;
    trie<std::string> artist_names;
    trie<std::string> album_names;
    trie<std::string> genre_names;

    mutable graph<std::string> artist_graph;
    mutable hash_table<std::string, std::string> artist_display;
    mutable trie<std::string> graph_names;
    mutable bool graph_dirty = true;

    static std::string make_key(const std::filesystem::path& path);
    static artist_key make_artist_key(const track& t, const std::string& key);
    static year_key make_year_key(const track& t, const std::string& key);

    const trie<std::string>* names_for(track_field f) const;

    void index_add(const track& t, const std::string& key);
    void index_remove(const track& t, const std::string& key);

    void build_artist_graph() const;
    std::string display_artist(const std::string& key) const;
};
