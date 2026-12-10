#include "cli/menu.h"

#include <iostream>
#include <string>
#include <vector>

#include "cli/console.h"
#include "cli/folder_picker.h"
#include "structures/strings.h"

namespace fs = std::filesystem;

namespace {

struct field_label {
    track_field field;
    const char* label;
    bool per_track;
};

const field_label field_labels[] = {
    {track_field::title, "title", true},
    {track_field::artist, "artist", false},
    {track_field::album, "album", false},
    {track_field::album_artist, "album artist", false},
    {track_field::genre, "genre", false},
    {track_field::date, "date", false},
    {track_field::track_number, "track", true},
    {track_field::disc_number, "disc", false},
    {track_field::comment, "comment", false},
    {track_field::isrc, "isrc", true},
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

const char* label_of(track_field f) {
    for (const auto& fl : field_labels)
        if (fl.field == f)
            return fl.label;
    return "?";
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

std::string lowered(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return s;
}

std::optional<std::vector<std::size_t>> parse_selection(const std::string& input, std::size_t max) {
    const std::string text = console::trim(input);
    std::vector<std::size_t> result;

    if (text == "all") {
        for (std::size_t i = 1; i <= max; ++i)
            result.push_back(i);
        return result;
    }

    std::vector<bool> chosen(max + 1, false);
    std::size_t start = 0;
    while (start <= text.size()) {
        std::size_t comma = text.find(',', start);
        if (comma == std::string::npos)
            comma = text.size();
        const std::string part = console::trim(text.substr(start, comma - start));
        start = comma + 1;

        std::size_t dash = part.find('-');
        auto first = console::to_number(part.substr(0, dash));
        auto last = dash == std::string::npos ? first : console::to_number(part.substr(dash + 1));
        if (!first || !last || *first == 0 || *first > *last || *last > max)
            return std::nullopt;

        for (std::size_t i = *first; i <= *last; ++i)
            if (!chosen[i]) {
                chosen[i] = true;
                result.push_back(i);
            }
    }
    return result;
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
        else if (choice == "10") show_tracks_to_fix();
        else if (choice == "11") find_text();
        else if (choice == "12") similar_names();
        else if (choice == "13") tags_from_filename();
        else if (choice == "14") related_artists();
        else if (choice == "15") artist_path();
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
              << "10. tracks to fix\n"
              << "11. find text\n"
              << "12. similar names\n"
              << "13. tags from filename\n"
              << "14. related artists\n"
              << "15. path between artists\n"
              << "0. exit\n";
}

void menu::open_folder() {
    std::cout << "choose a folder in the window that opened...\n";
    folder_choice choice = pick_folder("peach_tag - choose a music folder");

    if (choice.status == pick_status::picked) {
        load(choice.path);
        return;
    }
    if (choice.status == pick_status::cancelled) {
        std::cout << "cancelled\n";
        return;
    }

    std::cout << "could not open the folder window, type the path instead\n";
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
    return track_from_input(*line);
}

std::optional<fs::path> menu::track_from_input(const std::string& line) {
    if (listed.empty()) {
        std::cout << "list the tracks first (option 2)\n";
        return std::nullopt;
    }

    auto n = console::to_number(line);
    if (!n || *n == 0 || *n > listed.size() || !lib.get(listed[*n - 1])) {
        std::cout << "invalid track: \"" << line << "\"\n";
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
    if (listed.empty()) {
        std::cout << "list the tracks first (option 2)\n";
        return;
    }

    auto line = console::prompt("track number(s) (e.g. 3 or 1,4,7-10 or all): ");
    if (!line)
        return;

    auto selection = parse_selection(*line, listed.size());
    if (!selection) {
        std::cout << "invalid selection: \"" << *line << "\"\n";
        return;
    }

    std::vector<fs::path> paths;
    for (std::size_t n : *selection)
        if (lib.get(listed[n - 1]))
            paths.push_back(listed[n - 1]);

    if (paths.empty()) {
        std::cout << "those tracks are no longer in the library\n";
        return;
    }
    edit_tracks(paths);
}

void menu::print_common_fields(const std::vector<fs::path>& paths) const {
    std::cout << "  editing " << paths.size() << " tracks\n";
    for (std::size_t i = 0; i < field_count; ++i) {
        const field_label& f = field_labels[i];
        std::string shown;

        if (f.per_track) {
            shown = "(per track, edit one at a time)";
        } else {
            const std::string& first = field_value(*lib.get(paths[0]), f.field);
            bool same = true;
            for (const auto& p : paths)
                if (field_value(*lib.get(p), f.field) != first)
                    same = false;
            shown = same ? first : "(various)";
        }

        std::cout << "  " << padded(std::to_string(i + 1) + ".", 4) << padded(f.label, 13)
                  << ": " << shown << "\n";
    }
}

void menu::edit_tracks(const std::vector<fs::path>& paths) {
    const bool many = paths.size() > 1;

    while (true) {
        if (many)
            print_common_fields(paths);
        else
            print_fields(*lib.get(paths[0]));

        auto line = console::prompt("field to edit (number or name, enter to finish): ");
        if (!line || console::trim(*line).empty())
            return;

        const field_label* f = find_field(*line);
        if (!f) {
            std::cout << "invalid field: \"" << *line << "\"\n";
            continue;
        }
        if (many && f->per_track) {
            std::cout << f->label << " is different for each track, edit it one track at a time\n";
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

        for (const auto& p : paths)
            lib.set_field(p, f->field, *value);
        if (many)
            std::cout << f->label << " set on " << paths.size() << " tracks\n";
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

void menu::show_tracks_to_fix() {
    const std::size_t default_limit = 20;
    auto line = console::prompt("how many (enter = " + std::to_string(default_limit) + "): ");
    if (!line)
        return;

    std::size_t limit = default_limit;
    if (!console::trim(*line).empty()) {
        auto n = console::to_number(*line);
        if (!n || *n == 0) {
            std::cout << "invalid number: \"" << *line << "\"\n";
            return;
        }
        limit = *n;
    }

    fix_report report = lib.tracks_to_fix(limit);
    if (report.total == 0) {
        std::cout << "no missing fields (title, artist, album, genre, date, track) in "
                  << lib.size() << " track(s)\n";
        return;
    }

    std::cout << report.total << " track(s) with missing fields, showing the "
              << report.items.size() << " most incomplete:\n";

    listed.clear();
    for (std::size_t i = 0; i < report.items.size(); ++i) {
        const fix_item& item = report.items[i];
        listed.push_back(item.t->path);

        std::string missing;
        for (track_field f : item.missing)
            missing += (missing.empty() ? "" : ", ") + std::string(label_of(f));

        std::cout << padded(std::to_string(i + 1) + ".", 6) << display_name(*item.t)
                  << "\n      missing " << item.missing.size() << ": " << missing << "\n";
    }
}

void menu::find_text() {
    auto line = console::prompt("find text (anywhere in title, artist, album, genre, comment): ");
    if (!line || console::trim(*line).empty())
        return;

    listed.clear();
    for (const track* t : lib.find_text(*line))
        listed.push_back(t->path);

    if (listed.empty()) {
        std::cout << "no tracks contain \"" << *line << "\"\n";
        return;
    }
    print_listed(false);
}

void menu::similar_names() {
    auto line = console::prompt("field (artist, album or genre, enter = artist): ");
    if (!line)
        return;

    track_field f = track_field::artist;
    const std::string name = console::trim(*line);
    if (!name.empty()) {
        auto parsed = library::field_from_name(name);
        if (!parsed || !library::has_suggestions(*parsed) || *parsed == track_field::album_artist) {
            std::cout << "invalid field: \"" << *line << "\"\n";
            return;
        }
        f = *parsed;
    }

    const double threshold = 0.8;
    const std::vector<similar_pair> pairs = lib.similar_names(f, threshold);
    if (pairs.empty()) {
        std::cout << "no similar " << label_of(f) << " names found\n";
        return;
    }

    const auto describe = [](const name_match& m) {
        return "\"" + m.name + "\" (" + std::to_string(m.count) + " track" +
               (m.count == 1 ? "" : "s") + ")";
    };

    const std::size_t max_shown = 20;
    for (std::size_t i = 0; i < pairs.size() && i < max_shown; ++i) {
        const int percent = static_cast<int>(pairs[i].score * 100 + 0.5);
        std::cout << padded(std::to_string(i + 1) + ".", 5) << describe(pairs[i].first) << "  ~  "
                  << describe(pairs[i].second) << "  " << percent << "%\n";
    }
    if (pairs.size() > max_shown)
        std::cout << "  ... and " << pairs.size() - max_shown << " more\n";

    auto choice = console::prompt("pair to unify (enter to skip): ");
    if (!choice || console::trim(*choice).empty())
        return;
    auto n = console::to_number(*choice);
    if (!n || *n == 0 || *n > pairs.size() || *n > max_shown) {
        std::cout << "invalid pair: \"" << *choice << "\"\n";
        return;
    }
    const similar_pair& pair = pairs[*n - 1];

    std::cout << "1. " << pair.first.name << "\n2. " << pair.second.name << "\n";
    auto keep = console::prompt("keep which name? (1/2, enter to cancel): ");
    if (!keep || console::trim(*keep).empty())
        return;

    const std::string k = console::trim(*keep);
    if (k != "1" && k != "2") {
        std::cout << "invalid choice: \"" << *keep << "\"\n";
        return;
    }
    const std::string& to = k == "1" ? pair.first.name : pair.second.name;
    const std::string& from = k == "1" ? pair.second.name : pair.first.name;

    const std::size_t changed = lib.rename_value(f, from, to);
    std::cout << label_of(f) << " \"" << from << "\" -> \"" << to << "\" on " << changed
              << " track(s) (not saved yet)\n";
}

void menu::tags_from_filename() {
    if (listed.empty()) {
        std::cout << "list the tracks first (option 2)\n";
        return;
    }

    auto line = console::prompt("track number(s) (e.g. 3 or 1,4,7-10 or all): ");
    if (!line)
        return;
    auto selection = parse_selection(*line, listed.size());
    if (!selection) {
        std::cout << "invalid selection: \"" << *line << "\"\n";
        return;
    }

    std::cout << "fields: %title% %artist% %album% %album_artist% %genre% %date% %track% %disc% "
                 "%comment% %isrc%, use %skip% to ignore a part\n";
    auto mask_line = console::prompt("mask (e.g. %track% - %artist% - %title%): ");
    if (!mask_line || console::trim(*mask_line).empty())
        return;

    auto parts = parse_mask(*mask_line);
    if (!parts) {
        std::cout << "invalid mask: \"" << *mask_line << "\"\n";
        return;
    }
    for (const mask_part& part : *parts) {
        if (part.is_field && part.text != "skip" && !library::field_from_name(part.text)) {
            std::cout << "unknown field: %" << part.text << "%\n";
            return;
        }
    }

    struct planned {
        fs::path path;
        std::vector<std::pair<track_field, std::string>> values;
    };
    std::vector<planned> plan;
    std::vector<fs::path> not_matched;

    for (std::size_t n : *selection) {
        const fs::path& path = listed[n - 1];
        if (!lib.get(path))
            continue;

        auto values = apply_mask(*parts, path.stem().u8string());
        if (!values) {
            not_matched.push_back(path);
            continue;
        }

        planned p{path, {}};
        for (const auto& [field_name, value] : *values)
            if (field_name != "skip")
                p.values.push_back({*library::field_from_name(field_name), value});
        plan.push_back(p);
    }

    const std::size_t max_shown = 10;
    for (std::size_t i = 0; i < plan.size() && i < max_shown; ++i) {
        std::cout << "  " << plan[i].path.filename().u8string() << "\n";
        for (const auto& [field, value] : plan[i].values)
            std::cout << "      " << padded(label_of(field), 13) << ": " << value << "\n";
    }
    if (plan.size() > max_shown)
        std::cout << "  ... and " << plan.size() - max_shown << " more\n";
    for (std::size_t i = 0; i < not_matched.size() && i < max_shown; ++i)
        std::cout << "  does not match: " << not_matched[i].filename().u8string() << "\n";
    if (not_matched.size() > max_shown)
        std::cout << "  ... and " << not_matched.size() - max_shown << " more that do not match\n";

    if (plan.empty()) {
        std::cout << "no file name matches the mask\n";
        return;
    }
    if (!console::confirm("apply to " + std::to_string(plan.size()) + " track(s)?"))
        return;

    for (const planned& p : plan)
        for (const auto& [field, value] : p.values)
            lib.set_field(p.path, field, value);
    std::cout << plan.size() << " track(s) updated (not saved yet)\n";
}

std::optional<std::string> menu::ask_artist(const std::string& label) {
    auto line = console::prompt(label + " (end with * to search): ");
    if (!line || console::trim(*line).empty())
        return std::nullopt;

    std::string name = console::trim(*line);
    const bool searching = name.back() == '*';
    if (searching)
        name.pop_back();

    const std::vector<std::string> matches = lib.artists_starting_with(name);
    if (!searching) {
        for (const std::string& m : matches)
            if (lowered(m) == lowered(name))
                return m;
        std::cout << "no artist named \"" << name << "\" (try " << name << "*)\n";
        return std::nullopt;
    }

    if (matches.empty()) {
        std::cout << "no artist starts with \"" << name << "\"\n";
        return std::nullopt;
    }

    const std::size_t max_shown = 20;
    for (std::size_t i = 0; i < matches.size() && i < max_shown; ++i)
        std::cout << padded(std::to_string(i + 1) + ".", 5) << matches[i] << "\n";
    if (matches.size() > max_shown)
        std::cout << "  ... and " << matches.size() - max_shown << " more, type more letters\n";

    auto choice = console::prompt("choose (enter to cancel): ");
    if (!choice)
        return std::nullopt;
    auto n = console::to_number(*choice);
    if (!n || *n == 0 || *n > matches.size() || *n > max_shown) {
        if (!console::trim(*choice).empty())
            std::cout << "invalid choice: \"" << *choice << "\"\n";
        return std::nullopt;
    }
    return matches[*n - 1];
}

void menu::related_artists() {
    const graph_stats stats = lib.artist_graph_stats();
    std::cout << "artist graph: " << stats.artists << " artist(s), " << stats.links << " link(s)";
    if (!stats.components.empty())
        std::cout << ", " << stats.components.size() << " group(s), largest has " << stats.components[0];
    std::cout << "\n";

    auto name = ask_artist("artist");
    if (!name)
        return;

    const std::size_t max_depth = 2;
    const std::vector<related_artist> related = lib.related_artists(*name, max_depth);
    if (related.empty()) {
        std::cout << *name << " has no links to other artists in this library\n";
        return;
    }

    std::size_t current = 0;
    for (const related_artist& r : related) {
        if (r.distance != current) {
            current = r.distance;
            std::cout << (current == 1 ? "worked with " : "distance ") << (current == 1 ? *name : std::to_string(current))
                      << ":\n";
        }
        std::cout << "  " << r.name;
        if (r.weight > 0)
            std::cout << " (" << r.weight << ")";
        std::cout << "\n";
    }
}

void menu::artist_path() {
    auto from = ask_artist("from artist");
    if (!from)
        return;
    auto to = ask_artist("to artist");
    if (!to)
        return;

    const std::vector<std::string> path = lib.artist_path(*from, *to);
    if (path.empty()) {
        std::cout << "no connection between " << *from << " and " << *to
                  << " (they are in different groups of the graph)\n";
        return;
    }

    for (std::size_t i = 0; i < path.size(); ++i)
        std::cout << (i ? " -> " : "") << path[i];
    std::cout << "\n" << path.size() - 1 << " step(s)\n";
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
    if (lib.size() == 0) {
        std::cout << "library is empty\n";
        return;
    }

    auto line = console::prompt("track number (or \"all\"): ");
    if (!line)
        return;
    if (console::trim(*line) == "all") {
        remove_all();
        return;
    }

    auto path = track_from_input(*line);
    if (!path)
        return;

    const track* t = lib.get(*path);
    if (t->modified && !console::confirm("this track has unsaved changes, remove anyway?"))
        return;

    lib.remove(*path);
    std::cout << "removed from library (file not deleted)\n";
}

void menu::remove_all() {
    std::string question = "remove all " + std::to_string(lib.size()) +
                           " track(s) from the library? (files are not deleted)";
    if (std::size_t modified = lib.modified_count())
        question += "\n" + std::to_string(modified) + " track(s) have unsaved changes that will be lost.";

    if (!console::confirm(question))
        return;

    lib.clear();
    listed.clear();
    std::cout << "library cleared\n";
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

    while (true) {
        auto line = console::prompt("you have unsaved changes. save before exit? (y/n/c to cancel) ");
        if (!line)
            return true;

        const std::string answer = lowered(console::trim(*line));
        if (answer == "c")
            return false;
        if (answer == "n")
            return true;
        if (answer == "y") {
            save_all();
            return lib.modified_count() == 0;
        }
        std::cout << "invalid answer: \"" << *line << "\"\n";
    }
}
