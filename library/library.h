#pragma once

#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "structures/hash_table.h"
#include "tagger/track.h"

struct batch_result {
    std::size_t ok = 0;
    std::vector<std::filesystem::path> failed;
};

class library {
public:
    using progress_callback = std::function<void(std::size_t current, std::size_t total)>;

    batch_result load_directory(const std::filesystem::path& dir,
                                const progress_callback& on_progress = nullptr);
    bool load_file(const std::filesystem::path& path);

    track* get(const std::filesystem::path& path);
    const track* get(const std::filesystem::path& path) const;

    bool set_field(const std::filesystem::path& path, track_field f, const std::string& value);

    bool save(const std::filesystem::path& path);
    batch_result save_all();

    bool clear_tags(const std::filesystem::path& path);
    bool remove(const std::filesystem::path& path);

    template <typename F>
    void for_each(F f) const {
        tracks.for_each([&](const std::string&, const track& t) { f(t); });
    }

    std::size_t size() const { return tracks.size(); }
    std::size_t modified_count() const;

    static bool is_supported(const std::filesystem::path& path);

private:
    hash_table<std::string, track> tracks;

    static std::string make_key(const std::filesystem::path& path);
};
