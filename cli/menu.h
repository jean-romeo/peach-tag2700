#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "library/library.h"

class menu {
public:
    void run(const std::optional<std::filesystem::path>& initial_dir);

private:
    library lib;
    std::vector<std::filesystem::path> listed;

    void print_header() const;
    void print_options() const;

    void open_folder();
    void load(const std::filesystem::path& dir);
    void list_tracks();
    void filter_by_year();
    void search();
    void show_tracks_to_fix();
    void find_text();
    void similar_names();
    void tags_from_filename();
    void related_artists();
    void artist_path();
    std::optional<std::string> ask_artist(const std::string& label);
    void print_listed(bool show_year) const;
    void show_track();
    void edit_track();
    void edit_tracks(const std::vector<std::filesystem::path>& paths);
    void print_common_fields(const std::vector<std::filesystem::path>& paths) const;
    void clear_track();
    void remove_track();
    void remove_all();
    void save_all();
    bool confirm_exit();

    std::optional<std::filesystem::path> pick_track();
    std::optional<std::filesystem::path> track_from_input(const std::string& line);
    std::optional<std::string> choose_suggestion(track_field f, const std::string& prefix);
};
