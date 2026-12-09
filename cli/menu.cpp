#include "cli/menu.h"

#include <iostream>
#include <string>

#include "cli/console.h"

namespace fs = std::filesystem;

namespace {

struct field_label {
    track_field field;
    const char* label;
};

const field_label field_labels[] = {
    {track_field::title, "title"},
    {track_field::artist, "artist"},
    {track_field::album, "album"},
    {track_field::album_artist, "album artist"},
    {track_field::genre, "genre"},
    {track_field::date, "date"},
    {track_field::track_number, "track"},
    {track_field::disc_number, "disc"},
    {track_field::comment, "comment"},
    {track_field::isrc, "isrc"},
};

const std::size_t field_count = sizeof(field_labels) / sizeof(field_labels[0]);

const field_label* find_field(const std::string& input) {
    const std::string text = console::trim(input);

    if (auto n = console::to_number(text))
        return (*n >= 1 && *n <= field_count) ? &field_labels[*n - 1] : nullptr;

    for (const auto& f : field_labels)
        if (text == f.label)
            return &f;
    return nullptr;
}

std::string padded(const std::string& s, std::size_t width) {
    return s.size() >= width ? s : s + std::string(width - s.size(), ' ');
}

std::string display_name(const track& t) {
    if (t.artist.empty() && t.title.empty())
        return t.path.filename().u8string();
    return (t.artist.empty() ? "?" : t.artist) + " - " + (t.title.empty() ? "?" : t.title);
}

std::string format_length(int seconds) {
    std::string s = std::to_string(seconds % 60);
    return std::to_string(seconds / 60) + ":" + (s.size() < 2 ? "0" + s : s);
}

void print_fields(const track& t) {
    std::cout << "  file   : " << t.path.u8string() << "\n"
              << "  length : " << format_length(t.length_seconds)
              << (t.modified ? "   (modified, not saved)" : "") << "\n";
    for (std::size_t i = 0; i < field_count; ++i)
        std::cout << "  " << padded(std::to_string(i + 1) + ".", 4)
                  << padded(field_labels[i].label, 13) << ": "
                  << field_value(t, field_labels[i].field) << "\n";
}

}

void menu::run(const std::optional<fs::path>& initial_dir) {
    if (initial_dir)
        load(*initial_dir);

    while (true) {
        print_header();
        print_options();

        auto line = console::prompt("> ");
        if (!line) {
            std::cout << "\n";
            return;
        }

        const std::string choice = console::trim(*line);
        if (choice == "1")      open_folder();
        else if (choice == "2") list_tracks();
        else if (choice == "3") show_track();
        else if (choice == "4") edit_track();
        else if (choice == "5") clear_track();
        else if (choice == "6") remove_track();
        else if (choice == "7") save_all();
        else if (choice == "8") filter_by_year();
        else if (choice == "9") search();
        else if (choice == "0") {
            if (confirm_exit())
                return;
        }
        else
            std::cout << "invalid option: \"" << *line << "\"\n";
    }
}

void menu::print_header() const {
    std::cout << "\n=== peach_tag ===  " << lib.size() << " track(s)";
    if (std::size_t modified = lib.modified_count())
        std::cout << ", " << modified << " not saved";
    std::cout << "\n";
}

void menu::print_options() const {
    std::cout << "1. open folder\n"
              << "2. list tracks\n"
              << "3. show track\n"
              << "4. edit track\n"
              << "5. clear tags\n"
              << "6. remove from library\n"
              << "7. save all\n"
              << "8. filter by year\n"
              << "9. search\n"
              << "0. exit\n";
}

void menu::open_folder() {
    auto path = console::prompt("folder: ");
    if (!path || path->empty())
        return;

    std::string cleaned = *path;
    if (cleaned.size() >= 2 && cleaned.front() == '"' && cleaned.back() == '"')
        cleaned = cleaned.substr(1, cleaned.size() - 2);

    load(fs::u8path(cleaned));
}

void menu::load(const fs::path& dir) {
    std::cout << "loading " << dir.u8string() << "\n";
    batch_result r = lib.load_directory(dir, console::print_progress);

    std::cout << r.ok << " track(s) loaded";
    if (!r.failed.empty())
        std::cout << ", " << r.failed.size() << " failed";
    std::cout << "\n";

    const std::size_t max_shown = 10;
    for (std::size_t i = 0; i < r.failed.size() && i < max_shown; ++i)
        std::cout << "  failed: " << r.failed[i].u8string() << "\n";
    if (r.failed.size() > max_shown)
        std::cout << "  ... and " << r.failed.size() - max_shown << " more\n";

    listed.clear();
}

void menu::print_listed(bool show_year) const {
    for (std::size_t i = 0; i < listed.size(); ++i) {
        const track* t = lib.get(listed[i]);
        std::cout << padded(std::to_string(i + 1) + ".", 6);
        if (show_year)
            std::cout << library::year_of(*t) << "  ";
        std::cout << display_name(*t);
        if (!t->album.empty())
            std::cout << "  [" << t->album << "]";
        if (t->modified)
            std::cout << "  *";
        std::cout << "\n";
    }
}

void menu::list_tracks() {
    listed.clear();
    lib.for_each_sorted([&](const track& t) { listed.push_back(t.path); });

    if (listed.empty()) {
        std::cout << "library is empty\n";
        return;
    }
    print_listed(false);
}

void menu::filter_by_year() {
    auto from_line = console::prompt("from year: ");
    if (!from_line)
        return;
    auto to_line = console::prompt("to year (enter = same): ");
    if (!to_line)
        return;

    auto from = console::to_number(*from_line);
    auto to = console::trim(*to_line).empty() ? from : console::to_number(*to_line);
    if (!from || !to || *from > *to) {
        std::cout << "invalid range: \"" << *from_line << "\" to \"" << *to_line << "\"\n";
        return;
    }

    listed.clear();
    lib.for_each_in_years(static_cast<int>(*from), static_cast<int>(*to),
                          [&](const track& t) { listed.push_back(t.path); });

    if (listed.empty()) {
        std::cout << "no tracks between " << *from << " and " << *to << "\n";
        return;
    }
    print_listed(true);
}

std::optional<fs::path> menu::pick_track() {
    if (listed.empty()) {
        std::cout << "list the tracks first (option 2)\n";
        return std::nullopt;
    }

    auto line = console::prompt("track number: ");
    if (!line)
        return std::nullopt;

    auto n = console::to_number(*line);
    if (!n || *n == 0 || *n > listed.size() || !lib.get(listed[*n - 1])) {
        std::cout << "invalid track: \"" << *line << "\"\n";
        return std::nullopt;
    }
    return listed[*n - 1];
}

void menu::show_track() {
    auto path = pick_track();
    if (path)
        print_fields(*lib.get(*path));
}

void menu::edit_track() {
    auto path = pick_track();
    if (!path)
        return;

    while (true) {
        print_fields(*lib.get(*path));
        auto line = console::prompt("field to edit (number or name, enter to finish): ");
        if (!line || console::trim(*line).empty())
            return;

        const field_label* f = find_field(*line);
        if (!f) {
            std::cout << "invalid field: \"" << *line << "\"\n";
            continue;
        }
        const bool can_suggest = library::has_suggestions(f->field);
        auto value = console::prompt(std::string("new ") + f->label +
                                     (can_suggest ? " (empty clears, end with * to search): "
                                                  : " (empty clears): "));
        if (!value)
            return;

        if (can_suggest && !value->empty() && value->back() == '*') {
            auto chosen = choose_suggestion(f->field, value->substr(0, value->size() - 1));
            if (!chosen)
                continue;
            *value = *chosen;
        }

        lib.set_field(*path, f->field, *value);
    }
}

std::optional<std::string> menu::choose_suggestion(track_field f, const std::string& prefix) {
    const std::vector<name_match> matches = lib.suggest(f, prefix);
    if (matches.empty()) {
        std::cout << "nothing in the library starts with \"" << prefix << "\"\n";
        return std::nullopt;
    }

    const std::size_t max_shown = 20;
    for (std::size_t i = 0; i < matches.size() && i < max_shown; ++i)
        std::cout << padded(std::to_string(i + 1) + ".", 5) << matches[i].name << " ("
                  << matches[i].count << " track" << (matches[i].count == 1 ? "" : "s") << ")\n";
    if (matches.size() > max_shown)
        std::cout << "  ... and " << matches.size() - max_shown << " more, type more letters\n";

    auto line = console::prompt("choose (enter to cancel): ");
    if (!line)
        return std::nullopt;
    auto n = console::to_number(*line);
    if (!n || *n == 0 || *n > matches.size() || *n > max_shown) {
        if (!console::trim(*line).empty())
            std::cout << "invalid choice: \"" << *line << "\"\n";
        return std::nullopt;
    }
    return matches[*n - 1].name;
}

void menu::search() {
    auto line = console::prompt("search (start of any word in title, artist or album): ");
    if (!line || console::trim(*line).empty())
        return;

    listed.clear();
    for (const track* t : lib.search(*line))
        listed.push_back(t->path);

    if (listed.empty()) {
        std::cout << "no tracks match \"" << *line << "\"\n";
        return;
    }
    print_listed(false);
}

void menu::clear_track() {
    auto path = pick_track();
    if (!path)
        return;

    if (!console::confirm("remove all tags from " + path->filename().u8string() + "?"))
        return;

    std::cout << (lib.clear_tags(*path) ? "tags removed\n" : "could not write the file\n");
}

void menu::remove_track() {
    auto path = pick_track();
    if (!path)
        return;

    const track* t = lib.get(*path);
    if (t->modified && !console::confirm("this track has unsaved changes, remove anyway?"))
        return;

    lib.remove(*path);
    std::cout << "removed from library (file not deleted)\n";
}

void menu::save_all() {
    batch_result r = lib.save_all();
    std::cout << r.ok << " track(s) saved";
    if (!r.failed.empty())
        std::cout << ", " << r.failed.size() << " failed";
    std::cout << "\n";
    for (const auto& path : r.failed)
        std::cout << "  failed: " << path.u8string() << "\n";
}

bool menu::confirm_exit() {
    if (lib.modified_count() == 0)
        return true;

    auto answer = console::prompt("you have unsaved changes. save before exit? (y/n/c to cancel) ");
    if (!answer)
        return true;
    if (*answer == "c" || *answer == "C")
        return false;
    if (*answer == "y" || *answer == "Y") {
        save_all();
        return lib.modified_count() == 0;
    }
    return true;
}
