#include "structures/strings.h"

#include <algorithm>

std::vector<std::size_t> prefix_function(const std::string& pattern) {
    std::vector<std::size_t> prefix(pattern.size(), 0);
    for (std::size_t i = 1; i < pattern.size(); ++i) {
        std::size_t k = prefix[i - 1];
        while (k > 0 && pattern[i] != pattern[k])
            k = prefix[k - 1];
        if (pattern[i] == pattern[k])
            ++k;
        prefix[i] = k;
    }
    return prefix;
}

kmp_pattern::kmp_pattern(std::string p) : pattern(std::move(p)), prefix(prefix_function(pattern)) {}

std::size_t kmp_pattern::find(const std::string& text, std::size_t start) const {
    if (pattern.empty())
        return start <= text.size() ? start : npos;

    std::size_t matched = 0;
    for (std::size_t i = start; i < text.size(); ++i) {
        while (matched > 0 && text[i] != pattern[matched])
            matched = prefix[matched - 1];
        if (text[i] == pattern[matched])
            ++matched;
        if (matched == pattern.size())
            return i + 1 - pattern.size();
    }
    return npos;
}

std::vector<std::size_t> kmp_pattern::find_all(const std::string& text) const {
    std::vector<std::size_t> positions;
    if (pattern.empty())
        return positions;

    std::size_t matched = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        while (matched > 0 && text[i] != pattern[matched])
            matched = prefix[matched - 1];
        if (text[i] == pattern[matched])
            ++matched;
        if (matched == pattern.size()) {
            positions.push_back(i + 1 - pattern.size());
            matched = prefix[matched - 1];
        }
    }
    return positions;
}

std::u32string to_code_points(const std::string& utf8) {
    std::u32string out;
    std::size_t i = 0;
    while (i < utf8.size()) {
        unsigned char c = static_cast<unsigned char>(utf8[i]);
        std::size_t extra = c < 0x80 ? 0 : (c >> 5) == 0x6 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E ? 3 : 4;
        if (extra == 4 || i + extra >= utf8.size()) {
            out.push_back(0xFFFD);
            ++i;
            continue;
        }

        char32_t cp = extra == 0 ? c : c & (0x3F >> extra);
        bool valid = true;
        for (std::size_t k = 1; k <= extra; ++k) {
            unsigned char next = static_cast<unsigned char>(utf8[i + k]);
            if ((next >> 6) != 0x2) {
                valid = false;
                break;
            }
            cp = (cp << 6) | (next & 0x3F);
        }

        if (!valid) {
            out.push_back(0xFFFD);
            ++i;
            continue;
        }
        out.push_back(cp);
        i += extra + 1;
    }
    return out;
}

std::string to_utf8(const std::u32string& text) {
    std::string out;
    for (char32_t cp : text) {
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

namespace {

char32_t fold_char(char32_t c) {
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 'a';

    if (c >= 0xC0 && c <= 0xFF) {
        static const char latin1[] =
            "aaaaaa_ceeeeiiiidnooooo_ouuuuy__"
            "aaaaaa_ceeeeiiiidnooooo_ouuuuy_y";
        char mapped = latin1[c - 0xC0];
        if (mapped != '_')
            return static_cast<char32_t>(mapped);
        if (c == 0xC6 || c == 0xDE)
            return c + 0x20;
    }
    return c;
}

bool is_separator(char32_t c) {
    switch (c) {
    case ' ': case '\t': case '-': case '_': case '/': case ',': case ';': case ':':
    case '&': case '+':
        return true;
    default:
        return false;
    }
}

}

std::string fold(const std::string& text) {
    std::u32string cps = to_code_points(text);
    for (char32_t& c : cps)
        c = fold_char(c);
    return to_utf8(cps);
}

std::string normalize(const std::string& text) {
    std::u32string result;
    bool pending_space = false;

    for (char32_t c : to_code_points(text)) {
        c = fold_char(c);
        bool keep = c >= 0x80 || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (keep) {
            if (pending_space && !result.empty())
                result.push_back(' ');
            pending_space = false;
            result.push_back(c);
        } else if (is_separator(c)) {
            pending_space = true;
        }
    }

    const std::u32string the = U"the ";
    if (result.size() > the.size() && result.compare(0, the.size(), the) == 0)
        result.erase(0, the.size());
    return to_utf8(result);
}

std::size_t levenshtein(const std::u32string& a, const std::u32string& b) {
    std::vector<std::size_t> previous(b.size() + 1);
    std::vector<std::size_t> current(b.size() + 1);

    for (std::size_t j = 0; j <= b.size(); ++j)
        previous[j] = j;

    for (std::size_t i = 1; i <= a.size(); ++i) {
        current[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            std::size_t substitution = previous[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            std::size_t deletion = previous[j] + 1;
            std::size_t insertion = current[j - 1] + 1;
            current[j] = std::min({substitution, deletion, insertion});
        }
        previous.swap(current);
    }
    return previous[b.size()];
}

std::size_t levenshtein(const std::string& a, const std::string& b) {
    return levenshtein(to_code_points(a), to_code_points(b));
}

double similarity(const std::string& a, const std::string& b) {
    std::u32string na = to_code_points(normalize(a));
    std::u32string nb = to_code_points(normalize(b));
    std::size_t longest = std::max(na.size(), nb.size());
    if (longest == 0)
        return 1.0;
    return 1.0 - static_cast<double>(levenshtein(na, nb)) / static_cast<double>(longest);
}

namespace {

std::string trim(const std::string& s) {
    std::size_t first = s.find_first_not_of(" \t");
    if (first == std::string::npos)
        return "";
    std::size_t last = s.find_last_not_of(" \t");
    return s.substr(first, last - first + 1);
}

}

std::optional<std::vector<mask_part>> parse_mask(const std::string& mask) {
    std::vector<mask_part> parts;
    bool has_field = false;
    std::size_t i = 0;

    while (i < mask.size()) {
        if (mask[i] == '%') {
            std::size_t close = mask.find('%', i + 1);
            if (close == std::string::npos || close == i + 1)
                return std::nullopt;
            if (!parts.empty() && parts.back().is_field)
                return std::nullopt;
            parts.push_back({true, mask.substr(i + 1, close - i - 1)});
            has_field = true;
            i = close + 1;
        } else {
            std::size_t next = mask.find('%', i);
            if (next == std::string::npos)
                next = mask.size();
            parts.push_back({false, mask.substr(i, next - i)});
            i = next;
        }
    }

    if (!has_field)
        return std::nullopt;
    return parts;
}

std::optional<std::vector<std::pair<std::string, std::string>>> apply_mask(
    const std::vector<mask_part>& parts, const std::string& text) {
    std::vector<std::pair<std::string, std::string>> values;
    std::size_t pos = 0;

    for (std::size_t i = 0; i < parts.size(); ++i) {
        const mask_part& part = parts[i];

        if (!part.is_field) {
            if (text.compare(pos, part.text.size(), part.text) != 0)
                return std::nullopt;
            pos += part.text.size();
            continue;
        }

        std::size_t end = text.size();
        if (i + 1 < parts.size()) {
            end = kmp_pattern(parts[i + 1].text).find(text, pos);
            if (end == kmp_pattern::npos)
                return std::nullopt;
        }
        values.push_back({part.text, trim(text.substr(pos, end - pos))});
        pos = end;
    }

    if (pos != text.size())
        return std::nullopt;
    return values;
}
