#include "core/DescIni.h"

#include <algorithm>
#include <ranges>
#include <cctype>
#include <charconv>

namespace core
{
    namespace
    {
        std::string_view Trim(std::string_view a_s)
        {
            while (!a_s.empty() && std::isspace(static_cast<unsigned char>(a_s.front()))) {
                a_s.remove_prefix(1);
            }
            while (!a_s.empty() && std::isspace(static_cast<unsigned char>(a_s.back()))) {
                a_s.remove_suffix(1);
            }
            return a_s;
        }
    }

    std::optional<DescEntry> ParseDescLine(std::string_view a_line)
    {
        auto line = Trim(a_line);
        if (line.empty() || line.front() == ';' || line.front() == '#') {
            return std::nullopt;
        }
        const auto tilde = line.find('~');
        const auto bar = line.find('|');
        if (bar == std::string_view::npos) {
            return std::nullopt;
        }
        DescEntry entry;
        if (tilde == std::string_view::npos || tilde > bar) {
            // EditorID|Text
            const auto key = Trim(line.substr(0, bar));
            if (key.empty() || !std::ranges::all_of(key, [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-'; })) {
                return std::nullopt;
            }
            entry.editorID = std::string(key);
        } else {
        auto id = Trim(line.substr(0, tilde));
        if (id.size() > 2 && id[0] == '0' && (id[1] == 'x' || id[1] == 'X')) {
            id.remove_prefix(2);
        }
        const auto [ptr, ec] = std::from_chars(id.data(), id.data() + id.size(), entry.formID, 16);
        if (ec != std::errc() || ptr != id.data() + id.size()) {
            return std::nullopt;
        }
        entry.plugin = std::string(Trim(line.substr(tilde + 1, bar - tilde - 1)));
        if (entry.plugin.empty()) {
            return std::nullopt;
        }
        }
        auto rest = line.substr(bar + 1);
        // the priority is the part after the last '|', when it is a number
        if (const auto last = rest.rfind('|'); last != std::string_view::npos) {
            const auto prio = Trim(rest.substr(last + 1));
            int        value = 0;
            const auto [p, e] = std::from_chars(prio.data(), prio.data() + prio.size(), value);
            if (prio.empty()) {
                rest = rest.substr(0, last);  // "|text|": no priority
            } else if (e == std::errc() && p == prio.data() + prio.size()) {
                entry.priority = value;
                rest = rest.substr(0, last);
            }
        }
        entry.text = std::string(Trim(rest));
        if (entry.text.empty()) {
            return std::nullopt;
        }
        return entry;
    }

    std::vector<std::string> DescLines(std::string_view a_file)
    {
        std::vector<std::string> out;
        std::string              pending;
        const auto               quotesOpen = [](std::string_view a_s) { return std::ranges::count(a_s, '"') % 2 == 1; };
        std::size_t              start = 0;
        while (start <= a_file.size()) {
            auto end = a_file.find('\n', start);
            if (end == std::string_view::npos) {
                end = a_file.size();
            }
            std::string line(a_file.substr(start, end - start));
            start = end + 1;
            std::erase(line, '\r');
            if (!pending.empty()) {
                pending += ' ' + line;
                if (!quotesOpen(pending)) {
                    out.push_back(std::move(pending));
                    pending.clear();
                }
            } else if (line.find('|') != std::string::npos && line.front() != '#' && quotesOpen(line)) {
                pending = std::move(line);  // the quote closes on a later line
            } else {
                out.push_back(std::move(line));
            }
            if (end == a_file.size()) {
                break;
            }
        }
        if (!pending.empty()) {
            out.push_back(std::move(pending));
        }
        return out;
    }

    std::optional<std::string> ParseDescComment(std::string_view a_line)
    {
        auto line = Trim(a_line);
        if (line.empty() || line.front() != '#') {
            return std::nullopt;
        }
        line.remove_prefix(1);
        const auto bracket = line.find("[FormID");
        if (bracket == std::string_view::npos) {
            return std::nullopt;
        }
        const auto name = Trim(line.substr(0, bracket));
        if (name.empty()) {
            return std::nullopt;
        }
        return std::string(name);
    }

    std::string CleanIncantation(std::string_view a_text)
    {
        // the readable copy in quotes, when the words are given twice
        if (const auto close = a_text.rfind('"'); close != std::string_view::npos && close > 0) {
            if (const auto open = a_text.rfind('"', close - 1); open != std::string_view::npos && close > open + 1) {
                a_text = a_text.substr(open + 1, close - open - 1);
            }
        }
        std::string out;
        bool        inTag = false;
        bool        inBracket = false;
        for (const char c : a_text) {
            if (c == '<') {
                inTag = true;
                continue;
            }
            if (inTag) {
                inTag = c != '>';
                continue;
            }
            if (c == '[') {
                inBracket = true;
                continue;
            }
            if (inBracket) {
                inBracket = c != ']';
                continue;
            }
            if (c == '"' || c == '_') {
                continue;
            }
            const bool space = std::isspace(static_cast<unsigned char>(c)) != 0;
            if (space) {
                if (!out.empty() && out.back() != ' ') {
                    out.push_back(' ');
                }
                continue;
            }
            out.push_back(c);
        }
        while (!out.empty() && out.back() == ' ') {
            out.pop_back();
        }
        // a leading label
        std::string lower(out.size(), ' ');
        std::transform(out.begin(), out.end(), lower.begin(), [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
        for (const std::string_view label : { std::string_view("incantation:"), std::string_view("incantation -") }) {
            if (lower.starts_with(label)) {
                out = std::string(Trim(std::string_view(out).substr(label.size())));
                break;
            }
        }
        return out;
    }

    std::size_t LetterCount(std::string_view a_text)
    {
        std::size_t n = 0;
        for (const char c : a_text) {
            const auto u = static_cast<unsigned char>(c);
            n += std::isalpha(u) || u >= 0xC3;  // ASCII letters + the lead byte of accented Latin letters
        }
        return n;
    }
}
