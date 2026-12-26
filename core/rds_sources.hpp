// NEXUSWAVE-NODE-RDS - RadioText from a source outside the node: an HTTP address, the metadata of a stream (ICY), a TCP
// server or a file, with filters and a template.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Off from the factory. What comes from outside is data, never trusted: it is limited in size, never run, a redirection
// is not followed and only addresses of a local network are read. The result enters the engine as a "now playing" item,
// so it is on air only while the settings of the station also switch that input on. Nothing here opens a socket: the
// fetcher does (rds_sources_net.hpp on the node, a stand-in in the tests).

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/json.hpp"
#include "rds_day_names.hpp"
#include "rds_engine.hpp"

namespace nexuswave {

constexpr std::size_t kRdsSourceHttpMax = 16384;   // bytes of an HTTP answer
constexpr std::size_t kRdsSourceIcyMax = 81920;    // bytes read of a stream to reach its metadata
constexpr std::size_t kRdsSourceLineMax = 512;     // bytes of a line of a TCP server or of a file
constexpr std::size_t kRdsSourceMetaIntMax = 65536;
constexpr std::size_t kRdsSourceListMax = 8;       // words to block, to remove and replacements

struct RdsSourceConfig {
    std::string type = "off";  // off, http, icy, tcp or file
    std::string address;       // http and icy: http://a.b.c.d[:port][/path]; tcp: a.b.c.d:port; file: a name
    std::string field;         // the member of a JSON answer that holds the text, such as "now.title"
    int every_s = 15;          // 5 to 3600
    int hold_s = 120;          // after this long with no answer the text is taken away; 0 keeps it
    std::string pattern;       // empty: the format of the station; otherwise text with {artist}, {title} ...
    std::string language = "en";
    std::string text_case = "keep";  // keep, upper or title
    bool strip_brackets = false;
    int min_chars = 0;
    std::vector<std::string> block;   // an item with one of these words is dropped
    std::vector<std::string> remove;  // these are taken out of the texts
    std::vector<std::pair<std::string, std::string>> replace;
};

struct RdsEndpoint {
    std::uint32_t address = 0;  // host byte order
    int port = 0;
    std::string host;  // as written, "a.b.c.d:port"
    std::string path;
};

struct RdsSourceValue {
    std::string artist;
    std::string title;
    std::string text;
    bool empty() const { return artist.empty() && title.empty() && text.empty(); }
};

// Reads "a.b.c.d:port[/path]". Only a number address of a local network is taken: no names, so no look-up can be led away.
inline bool rds_source_endpoint(const std::string& text, int default_port, RdsEndpoint& out) {
    std::size_t at = 0;
    const auto number = [&text, &at](long maximum, long& value) {
        value = 0;
        std::size_t digits = 0;
        while (at < text.size() && text[at] >= '0' && text[at] <= '9' && digits < 6) {
            value = value * 10 + (text[at++] - '0');
            ++digits;
        }
        return digits > 0 && value <= maximum;
    };
    std::uint32_t address = 0;
    for (int i = 0; i < 4; ++i) {
        long part = 0;
        if (!number(255, part)) return false;
        address = (address << 8) | static_cast<std::uint32_t>(part);
        if (i < 3 && (at >= text.size() || text[at++] != '.')) return false;
    }
    long port = default_port;
    if (at < text.size() && text[at] == ':') {
        ++at;
        if (!number(65535, port)) return false;
    }
    if (port < 1 || !rds_local_address(address)) return false;
    std::string path = text.substr(at);
    if (!path.empty() && path[0] != '/') return false;
    for (const char c : path) {
        if (static_cast<unsigned char>(c) <= 0x20 || static_cast<unsigned char>(c) >= 0x7F) return false;
    }
    out.address = address;
    out.port = static_cast<int>(port);
    out.path = path.empty() ? "/" : path;
    out.host = text.substr(0, text.find(':') < at ? text.find(':') : at) + ":" + std::to_string(port);
    return true;
}

// Whether the address fits the type of source. A file is a plain relative name, never one that climbs out of its folder.
inline bool rds_source_address_ok(const std::string& type, const std::string& address, RdsEndpoint& out) {
    if (type == "http" || type == "icy") {
        return address.rfind("http://", 0) == 0 && rds_source_endpoint(address.substr(7), 80, out);
    }
    if (type == "tcp") return rds_source_endpoint(address, 0, out) && out.path == "/" && address.back() != '/';
    if (type != "file" || address.empty() || address[0] == '/' || address.find("..") != std::string::npos ||
        address.find('\\') != std::string::npos || address.find(':') != std::string::npos) {
        return false;
    }
    out.path = address;
    return true;
}

namespace source_detail {

inline bool whole(const std::string& text, int minimum, int maximum, int& out) {
    if (text.empty() || text.size() > 5 || text.find_first_not_of("0123456789") != std::string::npos) return false;
    int value = 0;
    for (const char c : text) value = value * 10 + (c - '0');
    if (value < minimum || value > maximum) return false;
    out = value;
    return true;
}

inline bool words(const std::string& text, std::vector<std::string>& out) {
    std::vector<std::string> list;
    for (std::size_t at = 0; at < text.size();) {
        std::size_t end = text.find(',', at);
        if (end == std::string::npos) end = text.size();
        if (end > at) list.push_back(text.substr(at, end - at));
        at = end + 1;
    }
    if (list.size() > kRdsSourceListMax) return false;
    out = list;
    return true;
}

inline std::string join(const std::vector<std::string>& list) {
    std::string out;
    for (const std::string& one : list) out += (out.empty() ? "" : ",") + one;
    return out;
}

inline void put_utf8(std::string& out, std::uint32_t c) {
    if (c < 0x80) {
        out += static_cast<char>(c);
    } else if (c < 0x800) {
        out += static_cast<char>(0xC0 | (c >> 6));
        out += static_cast<char>(0x80 | (c & 0x3F));
    } else if (c < 0x10000) {
        out += static_cast<char>(0xE0 | (c >> 12));
        out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (c & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (c >> 18));
        out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (c & 0x3F));
    }
}

// The code points of a UTF-8 text; false when it is not valid UTF-8.
inline bool code_points(const std::string& text, std::vector<std::uint32_t>& out) {
    out.clear();
    for (std::size_t at = 0; at < text.size();) {
        const std::uint32_t first = static_cast<unsigned char>(text[at]);
        const int more = first < 0x80 ? 0 : (first >> 5) == 6 ? 1 : (first >> 4) == 14 ? 2 : (first >> 3) == 30 ? 3 : -1;
        if (more < 0 || at + static_cast<std::size_t>(more) >= text.size()) return false;
        std::uint32_t value = more == 0 ? first : first & (0x3FU >> more);
        for (int i = 1; i <= more; ++i) {
            const std::uint32_t next = static_cast<unsigned char>(text[at + static_cast<std::size_t>(i)]);
            if ((next & 0xC0) != 0x80) return false;
            value = (value << 6) | (next & 0x3F);
        }
        out.push_back(value);
        at += static_cast<std::size_t>(more) + 1;
    }
    return true;
}

// The pairs of Latin Extended-A stand side by side, the capital first: true when c is in a stretch of them and gives
// whether it is the capital of its pair. Dotted and dotless i (0130, 0131) pair with ASCII letters and are left alone.
inline bool extended_pair(std::uint32_t c, bool& capital) {
    if ((c >= 0x100 && c <= 0x12F) || (c >= 0x132 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) capital = (c & 1U) == 0;
    else if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) capital = (c & 1U) == 1;
    else return false;
    return true;
}

// Capital and small letters of ASCII, Latin-1 and Latin Extended-A; other characters stay as they are.
inline std::uint32_t upper(std::uint32_t c) {
    bool capital = false;
    if (extended_pair(c, capital)) return capital ? c : c - 1;
    if (c == 0xFF) return 0x178;
    return (c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7) ? c - 0x20 : c;
}
inline std::uint32_t lower(std::uint32_t c) {
    bool capital = false;
    if (extended_pair(c, capital)) return capital ? c + 1 : c;
    if (c == 0x178) return 0xFF;
    return (c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) ? c + 0x20 : c;
}

inline std::string lowered(const std::string& text) {
    std::vector<std::uint32_t> points;
    if (!code_points(text, points)) return text;
    std::string out;
    for (const std::uint32_t c : points) put_utf8(out, lower(c));
    return out;
}

inline std::string cased(const std::string& text, const std::string& how) {
    std::vector<std::uint32_t> points;
    if (how == "keep" || !code_points(text, points)) return text;
    std::string out;
    bool start = true;
    for (const std::uint32_t c : points) {
        put_utf8(out, how == "upper" || start ? upper(c) : lower(c));
        start = c == ' ' || c == '(' || c == '-' || c == '.' || c == '/';
    }
    return out;
}

inline void replace_all(std::string& text, const std::string& find, const std::string& with) {
    if (find.empty()) return;
    for (std::size_t at = text.find(find); at != std::string::npos; at = text.find(find, at + with.size())) {
        text.replace(at, find.size(), with);
        if (text.size() > 4 * kRdsSourceLineMax) break;
    }
}

// Runs of blanks become one; none at the ends.
inline std::string squeeze(const std::string& text) {
    std::string out;
    for (const char c : text) {
        if (c == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += c;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

}  // namespace source_detail

// A text from outside as UTF-8 with no control characters: what is not valid UTF-8 is read as Latin-1, as many streams
// send it, and the signs that RDS does not have but that look like one it has are replaced.
inline std::string rds_source_clean(const std::string& raw) {
    const std::string cut = raw.substr(0, kRdsSourceLineMax);
    std::vector<std::uint32_t> points;
    if (!source_detail::code_points(cut, points)) {
        points.clear();
        for (const char c : cut) points.push_back(static_cast<unsigned char>(c));
    }
    std::string out;
    for (std::uint32_t c : points) {
        if (c == 0xFEFF) continue;
        if (c < 0x20 || (c >= 0x7F && c <= 0xA0)) c = ' ';
        if (c == 0x2018 || c == 0x2019) c = '\'';
        if (c == 0x201C || c == 0x201D) c = '"';
        if (c == 0x2013 || c == 0x2014) c = '-';
        if (c == 0x0142) c = 'l';
        if (c == 0x0141) c = 'L';
        if (c == 0x2026) {
            out += "...";
            continue;
        }
        source_detail::put_utf8(out, c);
    }
    return source_detail::squeeze(out);
}

// "artist<TAB>title", "artist - title" or only a text.
inline RdsSourceValue rds_source_line(const std::string& line) {
    RdsSourceValue value;
    const std::string text = line.substr(0, line.find_first_of("\r\n"));
    std::size_t at = text.find('\t');
    std::size_t length = 1;
    if (at == std::string::npos) {
        at = text.find(" - ");
        length = 3;
    }
    if (at == std::string::npos) {
        value.title = text;
    } else {
        value.artist = text.substr(0, at);
        value.title = text.substr(at + length);
    }
    return value;
}

// The text of an HTTP answer: a JSON object (the member named, or "artist", "title" and "text") or else its first line.
// The member named may go through lists by the number of the item, from 0, as in "0.now.song" or "shows.1.title".
inline bool rds_source_body(const std::string& body, const std::string& field, RdsSourceValue& out) {
    std::size_t start = body.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    start = body.find_first_not_of(" \t\r\n", start);
    out = RdsSourceValue{};
    if (start == std::string::npos) return true;  // nothing is playing
    Json json;
    // "[" also begins plain texts such as "[live] ...": it is a list only when the whole answer reads as one.
    const bool parsed = (body[start] == '{' || body[start] == '[') && parse_json(body.substr(start), json);
    if (!parsed) {
        if (body[start] == '{') return false;
        out = rds_source_line(body.substr(start));
        return body[start] != '<';  // markup is not read
    }
    if (!field.empty()) {
        const Json* node = &json;
        for (std::size_t at = 0; node != nullptr && at <= field.size();) {
            std::size_t end = field.find('.', at);
            if (end == std::string::npos) end = field.size();
            const std::string step = field.substr(at, end - at);
            if (node->type == Json::Type::kArray) {
                int index = 0;
                const bool fits = source_detail::whole(step, 0, 9999, index) && static_cast<std::size_t>(index) < node->items.size();
                node = fits ? node->items[static_cast<std::size_t>(index)].get() : nullptr;
            } else {
                node = node->member(step);
            }
            at = end + 1;
        }
        if (node == nullptr || node->type != Json::Type::kString) return false;
        out = rds_source_line(node->text);
        return true;
    }
    if (json.type != Json::Type::kObject) return false;  // a list needs the member to be named
    if (const std::string* artist = json.string_of("artist")) out.artist = *artist;
    if (const std::string* title = json.string_of("title")) out.title = *title;
    if (const std::string* text = json.string_of("text")) out.text = *text;
    return true;
}

// The body of an HTTP answer. Empty error text when it was taken. Only status 200: a redirection is not followed.
inline std::string rds_source_http(const std::string& answer, std::string& body) {
    const std::size_t head = answer.find("\r\n\r\n");
    if (head == std::string::npos) return "bad_answer";
    if (answer.compare(0, 7, "HTTP/1.") != 0 || answer.size() < 12 || answer.compare(9, 3, "200") != 0) return "not_ok";
    if (source_detail::lowered(answer.substr(0, head)).find("transfer-encoding:") != std::string::npos) return "chunked";
    body = answer.substr(head + 4);
    return "";
}

// The whole number of a header, or -1.
inline long rds_source_header(const std::string& head, const char* name) {
    const std::string low = source_detail::lowered(head);
    const std::size_t at = low.find(std::string("\r\n") + name + ":");
    if (at == std::string::npos) return -1;
    std::size_t i = at + 3 + std::string(name).size();
    while (i < low.size() && low[i] == ' ') ++i;
    long value = -1;
    for (int digits = 0; i < low.size() && low[i] >= '0' && low[i] <= '9' && digits < 8; ++i, ++digits) {
        value = (value < 0 ? 0 : value * 10) + (low[i] - '0');
    }
    return value;
}

enum class RdsIcy { kMore, kTitle, kNoChange, kBad };

// The StreamTitle of the first metadata block of an Icecast or Shoutcast stream asked with "Icy-MetaData: 1".
inline RdsIcy rds_source_icy(const std::string& answer, std::string& title) {
    const std::size_t head = answer.find("\r\n\r\n");
    if (head == std::string::npos) return answer.size() > kRdsSourceHttpMax ? RdsIcy::kBad : RdsIcy::kMore;
    const bool ok = answer.compare(0, 7, "ICY 200") == 0 || (answer.size() >= 12 && answer.compare(0, 7, "HTTP/1.") == 0 && answer.compare(9, 3, "200") == 0);
    const long interval = rds_source_header(answer.substr(0, head + 2), "icy-metaint");
    if (!ok || interval < 1 || interval > static_cast<long>(kRdsSourceMetaIntMax)) return RdsIcy::kBad;
    const std::size_t at = head + 4 + static_cast<std::size_t>(interval);
    if (answer.size() <= at) return RdsIcy::kMore;
    const std::size_t length = static_cast<std::size_t>(static_cast<unsigned char>(answer[at])) * 16;
    if (length == 0) return RdsIcy::kNoChange;
    if (answer.size() < at + 1 + length) return RdsIcy::kMore;
    const std::string block = answer.substr(at + 1, length);
    const std::size_t from = block.find("StreamTitle='");
    if (from == std::string::npos) return RdsIcy::kNoChange;
    std::size_t end = block.find("';", from + 13);
    if (end == std::string::npos) return RdsIcy::kBad;
    title = block.substr(from + 13, end - from - 13);
    return RdsIcy::kTitle;
}

// The filters. False when the item holds a blocked word or is too short: it is not shown.
inline bool rds_source_filter(const RdsSourceConfig& config, RdsSourceValue& value) {
    const auto one = [&config](const std::string& raw) {
        std::string text = rds_source_clean(raw);
        if (config.strip_brackets) {
            std::string kept;
            int depth = 0;
            for (const char c : text) {
                if (c == '(' || c == '[') ++depth;
                else if ((c == ')' || c == ']') && depth > 0) --depth;
                else if (depth == 0) kept += c;
            }
            text = kept;
        }
        for (const std::string& word : config.remove) source_detail::replace_all(text, word, "");
        for (const auto& rule : config.replace) source_detail::replace_all(text, rule.first, rule.second);
        return source_detail::cased(source_detail::squeeze(text), config.text_case);
    };
    const std::string all = source_detail::lowered(rds_source_clean(value.artist) + "\n" + rds_source_clean(value.title) +
                                                   "\n" + rds_source_clean(value.text));
    for (const std::string& word : config.block) {
        if (all.find(source_detail::lowered(word)) != std::string::npos) return false;
    }
    value.artist = one(value.artist);
    value.title = one(value.title);
    value.text = one(value.text);
    const std::size_t length = value.artist.size() + value.title.size() + value.text.size();
    return length >= static_cast<std::size_t>(config.min_chars);
}

// What the pattern makes: {artist}, {title}, {text}, {name} (of the station), {date}, {time} or {hhmm}, {weekday}, {wd}
// and {daymonth}. Empty when it names the source and the source gave nothing, or the time and the time is not known.
inline std::string rds_source_fill(const std::string& pattern, const RdsSourceValue& value, const std::string& name,
                                   const std::string& language, std::optional<std::uint64_t> local_seconds) {
    const RdsDayNames& names = rds_day_names(language);
    int day = 0;
    int month = 0;
    int weekday = 0;
    int year = 1970;
    if (local_seconds) {
        const long days = static_cast<long>(*local_seconds / 86400U);
        weekday = static_cast<int>((days + 3) % 7);  // 1970-01-01 was a Thursday
        const long z = days + 719468;
        const long era = z / 146097;
        const long doe = z - era * 146097;
        const long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        const long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        const long mp = (5 * doy + 2) / 153;
        day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
        month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
        year = static_cast<int>(yoe + era * 400 + (month <= 2 ? 1 : 0));
    }
    std::string out;
    bool from_source = false;
    bool had_source = false;
    for (std::size_t at = 0; at < pattern.size();) {
        const std::size_t end = pattern[at] == '{' ? pattern.find('}', at) : std::string::npos;
        if (end == std::string::npos) {
            out += pattern[at++];
            continue;
        }
        const std::string key = pattern.substr(at + 1, end - at - 1);
        const bool timed = key == "date" || key == "time" || key == "hhmm" || key == "weekday" || key == "wd" || key == "daymonth";
        if (timed && !local_seconds) return "";
        const std::uint64_t seconds = local_seconds.value_or(0);
        char number[48];
        if (key == "artist" || key == "title" || key == "text") {
            std::string part = key == "artist" ? value.artist : key == "title" ? value.title : value.text;
            if (key == "text" && part.empty()) {
                part = value.artist + (!value.artist.empty() && !value.title.empty() ? " - " : "") + value.title;
            }
            from_source = true;
            had_source = had_source || !part.empty();
            out += part;
        } else if (key == "name") {
            out += name;
        } else if (key == "time" || key == "hhmm") {
            std::snprintf(number, sizeof number, "%02d:%02d", static_cast<int>(seconds / 3600 % 24), static_cast<int>(seconds / 60 % 60));
            out += number;
        } else if (key == "date") {
            std::snprintf(number, sizeof number, "%02d/%02d/%04d", day, month, year);
            out += number;
        } else if (key == "weekday") {
            out += names.days[static_cast<std::size_t>(weekday)];
        } else if (key == "wd") {
            out += names.brief[static_cast<std::size_t>(weekday)];
        } else if (key == "daymonth") {
            out += std::to_string(day) + " " + names.months[static_cast<std::size_t>(month - 1)];
        } else {
            out += pattern.substr(at, end - at + 1);  // not a placeholder: as written
        }
        at = end + 1;
    }
    if (from_source && !had_source) return "";
    out = source_detail::squeeze(out);
    const std::size_t first = out.find_first_not_of(" -:|/");
    if (first == std::string::npos) return "";
    return out.substr(first, out.find_last_not_of(" -:|/") - first + 1);
}

// The line given to the "now playing" input of the engine; empty says that nothing is playing. With no pattern the
// artist and the title go apart, so that the format of the station and RadioText Plus apply.
inline std::string rds_source_compose(const RdsSourceConfig& config, const RdsSourceValue& value, const std::string& name,
                                      std::optional<std::uint64_t> local_seconds) {
    if (!config.pattern.empty()) {
        const std::string text = rds_source_fill(config.pattern, value, name, config.language, local_seconds);
        return text.empty() ? "" : "\t" + text;
    }
    if (!value.artist.empty() && !value.title.empty()) return value.artist + "\t" + value.title;
    const std::string only = !value.title.empty() ? value.title : !value.artist.empty() ? value.artist : value.text;
    return only.empty() ? "" : "\t" + only;
}

// One key of the source. Empty when taken, otherwise why not. An empty value goes back to the factory one.
inline std::string rds_source_set(RdsSourceConfig& config, const std::string& key, const std::string& value) {
    const RdsSourceConfig factory;
    RdsSourceConfig next = config;
    RdsEndpoint endpoint;
    for (const char c : value) {
        if (static_cast<unsigned char>(c) < 0x20) return "invalid_value";
    }
    if (value.size() > 160) return "too_long";
    if (key == "type") {
        next.type = value.empty() ? factory.type : value;
        if (next.type != "off" && next.type != "http" && next.type != "icy" && next.type != "tcp" && next.type != "file") return "type_invalid";
    } else if (key == "address") {
        next.address = value;
        const bool fits = value.empty() || rds_source_address_ok("http", value, endpoint) ||
                          rds_source_address_ok("tcp", value, endpoint) || rds_source_address_ok("file", value, endpoint);
        if (!fits) return "address_invalid";
    } else if (key == "field") {
        next.field = value;
    } else if (key == "every_s") {
        if (value.empty()) next.every_s = factory.every_s;
        else if (!source_detail::whole(value, 5, 3600, next.every_s)) return "every_s_invalid";
    } else if (key == "hold_s") {
        if (value.empty()) next.hold_s = factory.hold_s;
        else if (!source_detail::whole(value, 0, 3600, next.hold_s)) return "hold_s_invalid";
    } else if (key == "min_chars") {
        if (value.empty()) next.min_chars = factory.min_chars;
        else if (!source_detail::whole(value, 0, 64, next.min_chars)) return "min_chars_invalid";
    } else if (key == "template") {
        next.pattern = value;
    } else if (key == "language") {
        next.language = value.empty() ? factory.language : value;
        if (!rds_day_language(next.language)) return "language_invalid";
    } else if (key == "case") {
        next.text_case = value.empty() ? factory.text_case : value;
        if (next.text_case != "keep" && next.text_case != "upper" && next.text_case != "title") return "case_invalid";
    } else if (key == "strip_brackets") {
        if (!value.empty() && value != "0" && value != "1") return "strip_brackets_invalid";
        next.strip_brackets = value == "1";
    } else if (key == "block") {
        if (!source_detail::words(value, next.block)) return "too_many";
    } else if (key == "remove") {
        if (!source_detail::words(value, next.remove)) return "too_many";
    } else if (key == "replace") {
        // "find=>with" adds a rule; an empty value removes all of them.
        const std::size_t arrow = value.find("=>");
        if (value.empty()) {
            next.replace.clear();
        } else if (arrow == std::string::npos || arrow == 0) {
            return "replace_invalid";
        } else if (next.replace.size() >= kRdsSourceListMax) {
            return "too_many";
        } else {
            next.replace.emplace_back(value.substr(0, arrow), value.substr(arrow + 2));
        }
    } else {
        return "unknown_key";
    }
    config = next;
    return "";
}

// The configuration as the lines "key=value" that are kept.
inline std::string rds_source_write(const RdsSourceConfig& config) {
    std::string out = "type=" + config.type + "\naddress=" + config.address + "\nfield=" + config.field +
                      "\nevery_s=" + std::to_string(config.every_s) + "\nhold_s=" + std::to_string(config.hold_s) +
                      "\ntemplate=" + config.pattern + "\nlanguage=" + config.language + "\ncase=" + config.text_case +
                      "\nstrip_brackets=" + (config.strip_brackets ? "1" : "0") +
                      "\nmin_chars=" + std::to_string(config.min_chars) + "\nblock=" + source_detail::join(config.block) +
                      "\nremove=" + source_detail::join(config.remove) + "\n";
    for (const auto& rule : config.replace) out += "replace=" + rule.first + "=>" + rule.second + "\n";
    return out;
}

// What was kept. A line that does not fit leaves the source off: nothing is guessed.
inline RdsSourceConfig rds_source_read(const std::string& text) {
    RdsSourceConfig config;
    bool good = text.size() <= 8192;
    for (std::size_t at = 0; good && at < text.size();) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        const std::string line = text.substr(at, end - at);
        at = end + 1;
        if (line.empty()) continue;
        const std::size_t equal = line.find('=');
        if (equal == std::string::npos) {
            good = false;
            continue;
        }
        const std::string value = line.substr(equal + 1);
        // The joined lists may be longer than one typed value: take them as they are.
        const std::string key = line.substr(0, equal);
        if (key == "block") good = source_detail::words(value, config.block);
        else if (key == "remove") good = source_detail::words(value, config.remove);
        else good = rds_source_set(config, key, value).empty();
    }
    return good ? config : RdsSourceConfig{};
}

// What reads from outside. Each call takes a few seconds at most and gives an empty text or why it failed.
class RdsSourceFetcher {
public:
    virtual ~RdsSourceFetcher() = default;
    // Connects, sends request and reads until done() says there is enough, the other side closes or maximum bytes came.
    virtual std::string exchange(const RdsEndpoint& to, const std::string& request, std::size_t maximum,
                                 const std::function<bool(const std::string&)>& done, std::string& got) = 0;
    virtual std::string read_file(const std::string&, std::size_t, std::string&) { return "file_unsupported"; }
};

// Reads the source once. changed is false when a stream says that there is nothing new.
inline std::string rds_source_fetch(const RdsSourceConfig& config, RdsSourceFetcher& fetcher, RdsSourceValue& value,
                                    bool& changed) {
    changed = true;
    RdsEndpoint to;
    if (!rds_source_address_ok(config.type, config.address, to)) return "address_invalid";
    std::string got;
    if (config.type == "file") {
        const std::string error = fetcher.read_file(to.path, kRdsSourceHttpMax, got);
        if (!error.empty()) return error;
        return rds_source_body(got, config.field, value) ? "" : "unreadable";
    }
    if (config.type == "tcp") {
        const std::string error = fetcher.exchange(
            to, "", kRdsSourceLineMax, [](const std::string& data) { return data.find('\n') != std::string::npos; }, got);
        if (!error.empty() && got.empty()) return error;
        value = rds_source_line(got);
        return "";
    }
    std::string request = "GET " + to.path + " HTTP/1.0\r\nHost: " + to.host +
                          "\r\nUser-Agent: NEXUSWAVE-NODE-RDS\r\nConnection: close\r\n";
    if (config.type == "icy") {
        std::string title;
        RdsIcy found = RdsIcy::kMore;
        const std::string error = fetcher.exchange(
            to, request + "Icy-MetaData: 1\r\n\r\n", kRdsSourceIcyMax,
            [&](const std::string& data) {
                found = rds_source_icy(data, title);
                return found != RdsIcy::kMore;
            },
            got);
        found = rds_source_icy(got, title);
        if (found == RdsIcy::kNoChange) {
            changed = false;
            return "";
        }
        if (found != RdsIcy::kTitle) return !error.empty() ? error : "unreadable";
        value = rds_source_line(title);
        return "";
    }
    const std::string error = fetcher.exchange(
        to, request + "\r\n", kRdsSourceHttpMax,
        [](const std::string& data) {
            const std::size_t head = data.find("\r\n\r\n");
            if (head == std::string::npos) return false;
            const long length = rds_source_header(data.substr(0, head + 2), "content-length");
            return length >= 0 && data.size() >= head + 4 + static_cast<std::size_t>(length);
        },
        got);
    if (!error.empty()) return error;
    std::string body;
    const std::string bad = rds_source_http(got, body);
    if (!bad.empty()) return bad;
    return rds_source_body(body, config.field, value) ? "" : "unreadable";
}

class RdsSourceStore {
public:
    virtual ~RdsSourceStore() = default;
    virtual bool load(std::string& out) = 0;
    virtual bool save(const std::string& text) = 0;
};

// The source of one node: its configuration, the turns of reading and what it gives the engine. guard is the lock of
// the engine; it is never held while something is read from outside.
class RdsSources {
public:
    RdsSources(RdsLive& live, std::mutex& guard, RdsSourceStore& store, RdsSourceFetcher& fetcher)
        : live_(live), guard_(guard), store_(store), fetcher_(fetcher) {}

    void restore() {
        std::string text;
        const std::lock_guard<std::mutex> lock(mutex_);
        if (store_.load(text)) config_ = rds_source_read(text);
    }

    // One turn, called often from one thread. seconds: the clock given to RdsLive::tick.
    void poll(std::uint64_t seconds, std::optional<std::uint64_t> utc_seconds) {
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            utc_ = utc_seconds;
        }
        RdsSourceConfig config;
        unsigned generation = 0;
        bool due = false;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            config = config_;
            generation = generation_;
            due = generation != seen_ || seconds >= next_;
        }
        if (config.type == "off") {
            clear();
            seen_ = generation;
            state("off");
            return;
        }
        if (!due) return;
        if (generation != seen_) last_ok_ = seconds;
        seen_ = generation;
        next_ = seconds + static_cast<std::uint64_t>(config.every_s);
        bool input_on = false;
        int offset = 0;
        std::string name;
        {
            const std::lock_guard<std::mutex> lock(guard_);
            input_on = live_.scheduler().has_settings() && live_.base().inputs.now_playing;
            offset = live_.effective().clock_offset;
            name = live_.base().long_ps.empty() ? live_.base().ps : live_.base().long_ps;
        }
        if (!input_on) {  // nothing is read while the station does not take it
            fed_.clear();
            state("now_playing_off");
            return;
        }
        RdsSourceValue value;
        bool changed = true;
        const std::string error = rds_source_fetch(config, fetcher_, value, changed);
        if (stale(generation)) return;  // changed while it was read
        if (!error.empty()) {
            state(error);
            if (config.hold_s > 0 && seconds - last_ok_ >= static_cast<std::uint64_t>(config.hold_s)) clear();
            return;
        }
        last_ok_ = seconds;
        std::string line = fed_;
        if (changed) {
            std::optional<std::uint64_t> local;
            if (utc_seconds) local = *utc_seconds + static_cast<std::uint64_t>(static_cast<std::int64_t>(offset) * 1800);
            line = rds_source_filter(config, value) ? rds_source_compose(config, value, name, local) : "";
        }
        if (line.empty()) {
            clear();
            state("nothing");
            return;
        }
        feed(line, seconds);
        state("ok");
    }

    // "src test": reads the source once, now, and says what it gave and what would be shown. Nothing goes on air and it
    // works also while the station does not take "now playing", so a source can be tried before it is switched on.
    std::string try_once() {
        RdsSourceConfig config;
        std::optional<std::uint64_t> utc;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            config = config_;
            utc = utc_;
        }
        if (config.type == "off") return "the source is off: src set type http|icy|tcp|file";
        RdsSourceValue value;
        bool changed = true;
        const std::string error = rds_source_fetch(config, fetcher_, value, changed);
        if (!error.empty()) return "result=" + error;
        if (!changed) return "result=no_title";
        std::string name;
        int offset = 0;
        {
            const std::lock_guard<std::mutex> lock(guard_);
            offset = live_.effective().clock_offset;
            name = live_.base().long_ps.empty() ? live_.base().ps : live_.base().long_ps;
        }
        std::string out = "artist=" + rds_source_clean(value.artist) + "\ntitle=" + rds_source_clean(value.title) +
                          "\ntext=" + rds_source_clean(value.text) + "\n";
        if (!rds_source_filter(config, value)) return out + "result=filtered";
        std::optional<std::uint64_t> local;
        if (utc) local = *utc + static_cast<std::uint64_t>(static_cast<std::int64_t>(offset) * 1800);
        std::string line = rds_source_compose(config, value, name, local);
        if (line.empty()) return out + "result=nothing";
        if (line[0] == '\t') line.erase(0, 1);
        for (char& c : line) {
            if (c == '\t') c = '|';
        }
        return out + "would_show=" + line + "\nresult=ok";
    }

    // "src", "src help", "src test" and "src set <key> [value]" on the serial port.
    bool command(const std::string& line, std::string& answer) {
        static const char* const kUsage =
            "src | src test | src set <key> [value]\nkeys: type (off|http|icy|tcp|file) address field every_s hold_s template "
            "language case (keep|upper|title) strip_brackets min_chars block remove replace";
        if (line != "src" && line.rfind("src ", 0) != 0) return false;
        if (line == "src test") {
            answer = try_once();
            return true;
        }
        const std::lock_guard<std::mutex> lock(mutex_);
        if (line == "src") {
            answer = rds_source_write(config_) + "state=" + state_ + "\non_air=" + shown_ + "\n";
            return true;
        }
        if (line.rfind("src set ", 0) != 0) {
            answer = kUsage;
            return true;
        }
        const std::string rest = line.substr(8);
        const std::size_t space = rest.find(' ');
        const std::string key = rest.substr(0, space);
        const std::string value = space == std::string::npos ? std::string() : rest.substr(space + 1);
        RdsSourceConfig next = config_;
        const std::string refusal = rds_source_set(next, key, value);
        if (!refusal.empty()) {
            answer = "not accepted: " + refusal;
        } else if (!store_.save(rds_source_write(next))) {
            answer = "could not be saved";
        } else {
            config_ = next;
            ++generation_;
            answer = "kept: " + key + "=" + value;
        }
        return true;
    }

    std::string current_state() {
        const std::lock_guard<std::mutex> lock(mutex_);
        return state_;
    }

private:
    bool stale(unsigned generation) {
        const std::lock_guard<std::mutex> lock(mutex_);
        return generation != generation_;
    }

    void state(const std::string& text) {
        const std::lock_guard<std::mutex> lock(mutex_);
        state_ = text;
        shown_ = fed_.substr(fed_.empty() || fed_[0] != '\t' ? 0 : 1);
        for (char& c : shown_) {
            if (c == '\t') c = '|';
        }
    }

    // Gives the engine a line when it is new, when the item has gone or before the engine would let it go. A line that
    // has not changed is otherwise left alone, so that a newer RadioText of another input stays.
    void feed(const std::string& line, std::uint64_t seconds) {
        const std::lock_guard<std::mutex> lock(guard_);
        const int hold = live_.base().inputs.now_playing_hold;
        const bool old = hold > 0 && seconds - fed_at_ >= static_cast<std::uint64_t>(hold) / 2;
        if (line == fed_ && live_.item_on_air() && !old) return;
        if (live_.now_playing(line)) {
            fed_ = line;
            fed_at_ = seconds;
        }
    }

    // Takes away what this source had put; another input's item is left when this one put nothing.
    void clear() {
        if (fed_.empty()) return;
        const std::lock_guard<std::mutex> lock(guard_);
        live_.now_playing("");
        fed_.clear();
    }

    RdsLive& live_;
    std::optional<std::uint64_t> utc_;  // the time of the last turn, for "src test"
    std::mutex& guard_;
    RdsSourceStore& store_;
    RdsSourceFetcher& fetcher_;
    std::mutex mutex_;  // of config_, generation_, state_ and shown_
    RdsSourceConfig config_;
    unsigned generation_ = 1;
    std::string state_ = "off";
    std::string shown_;
    // Of the thread that polls only.
    unsigned seen_ = 0;
    std::uint64_t next_ = 0;
    std::uint64_t last_ok_ = 0;
    std::uint64_t fed_at_ = 0;
    std::string fed_;
};

}  // namespace nexuswave
