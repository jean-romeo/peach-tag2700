#pragma once

#include <filesystem>
#include <string>

enum class pick_status {
    picked,
    cancelled,
    unavailable,
};

struct folder_choice {
    pick_status status;
    std::filesystem::path path;
};

folder_choice pick_folder(const std::string& title);
