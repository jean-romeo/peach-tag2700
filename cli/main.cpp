#include <filesystem>
#include <optional>

#include "cli/console.h"
#include "cli/menu.h"

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
#else
int main(int argc, char* argv[]) {
#endif
    console::init();

    std::optional<std::filesystem::path> initial_dir;
    if (argc > 1)
        initial_dir = std::filesystem::path(argv[1]);

    menu m;
    m.run(initial_dir);
    return 0;
}
