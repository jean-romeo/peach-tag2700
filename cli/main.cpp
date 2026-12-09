#include <filesystem>
#include <iostream>

#include "tagger/tagger.h"

#ifdef _WIN32
#include <windows.h>
#endif

static void print_track(const track& t) {
    std::cout << "file         : " << t.path.filename().u8string() << "\n"
              << "title        : " << t.title << "\n"
              << "artist       : " << t.artist << "\n"
              << "album        : " << t.album << "\n"
              << "album artist : " << t.album_artist << "\n"
              << "genre        : " << t.genre << "\n"
              << "date         : " << t.date << "\n"
              << "track        : " << t.track_number << "\n"
              << "disc         : " << t.disc_number << "\n"
              << "comment      : " << t.comment << "\n"
              << "isrc         : " << t.isrc << "\n"
              << "length       : " << t.length_seconds / 60 << ":"
              << (t.length_seconds % 60 < 10 ? "0" : "") << t.length_seconds % 60 << "\n";
}

static int run(const std::filesystem::path& path) {
    auto t = tagger::read_track(path);
    if (!t) {
        std::cerr << "could not read tags from: " << path.u8string() << "\n";
        return 1;
    }
    print_track(*t);
    return 0;
}

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
#else
int main(int argc, char* argv[]) {
#endif
    if (argc < 2) {
        std::cerr << "usage: peach_tag <music file>\n";
        return 1;
    }
    return run(std::filesystem::path(argv[1]));
}
