#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class kmp_pattern {
public:
    explicit kmp_pattern(std::string pattern);

    std::size_t find(const std::string& text, std::size_t start = 0) const;
    std::vector<std::size_t> find_all(const std::string& text) const;
    bool found_in(const std::string& text) const { return find(text) != npos; }

    const std::vector<std::size_t>& table() const { return prefix; }

    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

private:
    std::string pattern;
    std::vector<std::size_t> prefix;
};

std::vector<std::size_t> prefix_function(const std::string& pattern);

std::u32string to_code_points(const std::string& utf8);
std::string to_utf8(const std::u32string& text);

std::string fold(const std::string& text);
std::string normalize(const std::string& text);

std::size_t levenshtein(const std::u32string& a, const std::u32string& b);
std::size_t levenshtein(const std::string& a, const std::string& b);
double similarity(const std::string& a, const std::string& b);

struct mask_part {
    bool is_field;
    std::string text;
};

std::optional<std::vector<mask_part>> parse_mask(const std::string& mask);
std::optional<std::vector<std::pair<std::string, std::string>>> apply_mask(
    const std::vector<mask_part>& parts, const std::string& text);
