#pragma once

#include <cstddef>
#include <optional>
#include <string>

namespace console {

void init();
std::optional<std::string> read_line();
std::optional<std::string> prompt(const std::string& label);
std::string trim(const std::string& s);
std::optional<std::size_t> to_number(const std::string& text);
bool confirm(const std::string& question);
void print_progress(std::size_t current, std::size_t total);

}
