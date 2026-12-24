// NEXUSWAVE-AUDIO-DSP - the settings of the RDS of a station: model, strict validation and text form.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The same rules and the same text form are used by the editor of NEXUSWAVE-STUDIO (docs/RDS.md).

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "rds_charset.hpp"

namespace nexuswave::dsp {

constexpr std::size_t kRdsPsLength = 8;
constexpr std::size_t kRdsTextLength = 64;  // RadioText and scrolling text
constexpr std::size_t kRdsMaxAf = 25;
constexpr std::size_t kRdsMaxOtherNetworks = 8;
constexpr std::size_t kRdsMaxMapped = 4;
constexpr std::size_t kRdsMaxFileBytes = 8192;
constexpr std::size_t kRdsPtynLength = 8;
constexpr std::size_t kRdsLongPsBytes = 32;    // the long programme name is UTF-8: bytes, not characters
constexpr std::size_t kRdsMaxTitle = 64;       // RadioText Plus: the first tag holds 64 characters, the second 32
constexpr std::size_t kRdsMaxArtist = 32;
constexpr std::size_t kRdsMaxSequence = 32;
constexpr std::size_t kRdsMaxPsFrames = 40;
constexpr int kRdsLowestFrameRepeat = 2;  // a receiver wants to see a name twice before it shows it
constexpr int kRdsHighestFrameRepeat = 99;

// Frequencies are whole tenths of MHz: 987 is 98.7 MHz. Alternative frequencies cover 87.6 to 107.9 MHz.
constexpr int kRdsLowestAf = 876;
constexpr int kRdsHighestAf = 1079;

// Clock offsets are half hours from UTC: -12:00 to +14:00.
constexpr int kRdsLowestOffset = -24;
constexpr int kRdsHighestOffset = 28;

// Another network announced by enhanced other networks (group 14). Texts are UTF-8.
struct RdsOtherNetwork {
    std::uint16_t pi = 0;
    std::string ps;
    bool tp = false;
    bool ta = false;
    std::uint8_t pty = 0;
    std::vector<int> af;
    std::vector<std::pair<int, int>> mapped;  // frequency of this station, frequency of the other network
};

// One name of a list of names: the text is UTF-8, at most eight characters of the RDS set.
struct RdsPsFrame {
    int repeat = kRdsLowestFrameRepeat;  // complete transmissions before the next one
    std::string text;
};

struct RdsConfig {
    std::uint16_t pi = 0;
    std::string ps;                 // static name, up to eight characters
    bool scroll = false;            // send scroll_text in eight character frames instead of the static name
    bool framed = false;            // send ps_frames in turn instead of the static name
    std::vector<RdsPsFrame> ps_frames;
    std::string scroll_text;        // up to 64 characters
    int scroll_step = 1;            // characters the window moves each time, 1 to 8
    int scroll_repeat = 2;          // complete transmissions of each frame, 2 to 16
    std::string radio_text;         // up to 64 characters; empty sends no RadioText
    bool keep_ab = false;           // a changed RadioText does not flip the A/B flag, so receivers do not clear it
    std::uint8_t pty = 0;
    bool tp = false;
    bool ta = false;
    bool music = true;
    bool stereo = true;
    bool artificial_head = false;
    bool compressed = false;
    bool dynamic_pty = false;
    std::vector<int> af;
    bool clock = false;
    int clock_offset = 0;           // half hours
    std::vector<RdsOtherNetwork> other_networks;
    std::string ptyn;               // programme type name, up to eight characters; empty sends none (group 10A)
    int ecc = -1;                   // extended country code (group 1A); -1 sends none
    int lic = -1;                   // language identification code, 0 to 127 (group 1A); -1 sends none
    std::string long_ps;            // long programme name, up to 32 bytes of UTF-8 (group 15A)
    std::string rtplus_title;       // RadioText Plus: the part of radio_text that is the title of what plays
    std::string rtplus_artist;      // and the part that is its artist (groups 3A and 11A)
    std::vector<int> sequence;      // group types (version A) in the order they are sent; empty: the engine chooses
};

// The country code, the first of the four hexadecimal digits, is never zero.
inline bool rds_pi_valid(std::uint16_t pi) { return (pi >> 12) != 0; }

namespace rds_detail {

inline bool text_fits(const std::string& text, std::size_t maximum) {
    std::string codes;
    return rds_encode_text(text, codes) && codes.size() <= maximum;
}

// UTF-8 that is well formed and has no control character.
inline bool long_text_valid(const std::string& text) {
    if (text.size() > kRdsLongPsBytes) return false;
    std::size_t at = 0;
    char32_t character = 0;
    while (at < text.size()) {
        if (!rds_read_utf8(text, at, character) || character < 0x20 || character == 0x7F) return false;
    }
    return true;
}

// A RadioText Plus tag names a part of the RadioText.
inline bool tag_valid(const std::string& tag, const std::string& radio_text) {
    if (tag.empty()) return true;
    std::string part;
    std::string whole;
    return rds_encode_text(tag, part) && rds_encode_text(radio_text, whole) && part.size() <= kRdsMaxTitle &&
           whole.find(part) != std::string::npos;
}

inline bool sequence_type_known(int type) {
    return type == 0 || type == 1 || type == 2 || type == 3 || type == 10 || type == 11 || type == 14 || type == 15;
}

inline bool af_list_valid(const std::vector<int>& list) {
    std::set<int> seen;
    for (const int frequency : list) {
        if (frequency < kRdsLowestAf || frequency > kRdsHighestAf || !seen.insert(frequency).second) {
            return false;
        }
    }
    return list.size() <= kRdsMaxAf;
}

}  // namespace rds_detail

// Every rule the settings break, as short codes; empty means they can be sent. Each code appears once.
inline std::vector<std::string> rds_validate(const RdsConfig& config) {
    std::vector<std::string> errors;
    const auto add = [&errors](const char* code) {
        if (std::find(errors.begin(), errors.end(), code) == errors.end()) {
            errors.push_back(code);
        }
    };
    if (!rds_pi_valid(config.pi)) add("pi_invalid");
    if (!rds_detail::text_fits(config.ps, kRdsPsLength)) add("ps_invalid");
    if (!rds_detail::text_fits(config.scroll_text, kRdsTextLength) || (config.scroll && config.scroll_text.empty())) {
        add("scroll_text_invalid");
    }
    if (config.framed && config.ps_frames.empty()) add("ps_frame_invalid");
    if (config.ps_frames.size() > kRdsMaxPsFrames) add("ps_frame_invalid");
    for (const RdsPsFrame& frame : config.ps_frames) {
        if (frame.repeat < kRdsLowestFrameRepeat || frame.repeat > kRdsHighestFrameRepeat ||
            !rds_detail::text_fits(frame.text, kRdsPsLength)) {
            add("ps_frame_invalid");
        }
    }
    if (config.scroll_step < 1 || config.scroll_step > 8) add("scroll_step_invalid");
    if (config.scroll_repeat < 2 || config.scroll_repeat > 16) add("scroll_repeat_invalid");
    if (!rds_detail::text_fits(config.radio_text, kRdsTextLength)) add("radiotext_invalid");
    if (config.pty > 31) add("pty_invalid");
    if (!rds_detail::af_list_valid(config.af)) add("af_invalid");
    if (config.clock_offset < kRdsLowestOffset || config.clock_offset > kRdsHighestOffset) add("clock_offset_invalid");
    if (config.other_networks.size() > kRdsMaxOtherNetworks) add("eon_too_many");
    if (!rds_detail::text_fits(config.ptyn, kRdsPtynLength)) add("ptyn_invalid");
    if (config.ecc < -1 || config.ecc > 255) add("ecc_invalid");
    if (config.lic < -1 || config.lic > 127) add("lic_invalid");
    if (!rds_detail::long_text_valid(config.long_ps)) add("long_ps_invalid");
    std::string artist;
    if (!rds_detail::tag_valid(config.rtplus_title, config.radio_text)) add("rtplus_title_invalid");
    if (!rds_detail::tag_valid(config.rtplus_artist, config.radio_text)) add("rtplus_artist_invalid");
    // Two tags travel together: one of them has to fit in the shorter place.
    if (rds_encode_text(config.rtplus_artist, artist) && artist.size() > kRdsMaxArtist && !config.rtplus_title.empty()) {
        add("rtplus_artist_invalid");
    }
    if (!config.sequence.empty()) {
        std::size_t names = 0;
        bool known = config.sequence.size() <= kRdsMaxSequence;
        for (const int type : config.sequence) {
            known = known && rds_detail::sequence_type_known(type);
            names += type == 0 ? 1U : 0U;
        }
        if (!known) add("sequence_invalid");
        // The name, the traffic flags and the frequencies travel in 0A: it keeps at least two groups in five.
        if (names * 5 < config.sequence.size() * 2) add("sequence_needs_0a");
    }
    std::set<std::uint16_t> seen;
    bool other_traffic = false;
    for (const RdsOtherNetwork& other : config.other_networks) {
        if (!rds_pi_valid(other.pi) || other.pi == config.pi || !seen.insert(other.pi).second) add("eon_pi_invalid");
        if (!rds_detail::text_fits(other.ps, kRdsPsLength)) add("eon_ps_invalid");
        if (other.pty > 31) add("eon_pty_invalid");
        if (other.ta && !other.tp) add("eon_ta_without_tp");
        if (!rds_detail::af_list_valid(other.af)) add("eon_af_invalid");
        if (other.mapped.size() > kRdsMaxMapped) add("eon_map_invalid");
        for (const auto& pair : other.mapped) {
            if (pair.first < kRdsLowestAf || pair.first > kRdsHighestAf || pair.second < kRdsLowestAf ||
                pair.second > kRdsHighestAf) {
                add("eon_map_invalid");
            }
        }
        other_traffic = other_traffic || other.tp;
    }
    // TA without TP says "I carry information about a station with traffic announcements": there must be one.
    if (config.ta && !config.tp && !other_traffic) add("ta_without_tp");
    return errors;
}

// The text form: one "key=value" per line, the first line "nexuswave-rds=1". The keys after "eon.pi" that start with
// "eon." belong to that network. An unknown or repeated key, or a value that cannot be read, refuses the whole text.
struct RdsParseResult {
    bool ok = false;
    int line = 0;  // line of the first problem, from 1
    RdsConfig config;
};

namespace rds_detail {

inline bool read_number(const std::string& text, int lowest, int highest, int& value) {
    const bool negative = !text.empty() && text[0] == '-';
    const std::size_t start = negative ? 1 : 0;
    if (text.size() == start || text.size() - start > 4) return false;
    int result = 0;
    for (std::size_t i = start; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
        result = result * 10 + (text[i] - '0');
    }
    result = negative ? -result : result;
    if (result < lowest || result > highest) return false;
    value = result;
    return true;
}

inline bool read_flag(const std::string& text, bool& value) {
    if (text != "0" && text != "1") return false;
    value = text == "1";
    return true;
}

inline bool read_pi(const std::string& text, std::uint16_t& value) {
    if (text.size() != 4) return false;
    unsigned result = 0;
    for (const char c : text) {
        unsigned digit = 0;
        if (c >= '0' && c <= '9') digit = static_cast<unsigned>(c - '0');
        else if (c >= 'A' && c <= 'F') digit = static_cast<unsigned>(c - 'A' + 10);
        else return false;
        result = (result << 4) | digit;
    }
    value = static_cast<std::uint16_t>(result);
    return true;
}

// "98.7" is 987: two or three digits, a point and one decimal.
inline bool read_frequency(const std::string& text, int& value) {
    const std::size_t point = text.size() >= 2 ? text.size() - 2 : 0;
    if (text.size() < 4 || text.size() > 5 || text[point] != '.') return false;
    return read_number(text.substr(0, point) + text.substr(point + 1), 0, 9999, value) && text[0] != '-';
}

inline std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    for (std::size_t at = text.find(separator); at != std::string::npos; at = text.find(separator, start)) {
        parts.push_back(text.substr(start, at - start));
        start = at + 1;
    }
    parts.push_back(text.substr(start));
    return parts;
}

inline bool read_frequencies(const std::string& text, std::vector<int>& list) {
    list.clear();
    if (text.empty()) return true;
    for (const std::string& part : split(text, ',')) {
        int frequency = 0;
        if (!read_frequency(part, frequency) || list.size() > kRdsMaxAf) return false;
        list.push_back(frequency);
    }
    return true;
}

inline bool read_mapped(const std::string& text, std::vector<std::pair<int, int>>& list) {
    list.clear();
    if (text.empty()) return true;
    for (const std::string& part : split(text, ',')) {
        const std::vector<std::string> sides = split(part, '>');
        int tuned = 0;
        int other = 0;
        if (sides.size() != 2 || !read_frequency(sides[0], tuned) || !read_frequency(sides[1], other) ||
            list.size() > kRdsMaxMapped) {
            return false;
        }
        list.emplace_back(tuned, other);
    }
    return true;
}

// Two hexadecimal digits in capitals.
inline bool read_byte(const std::string& text, int& value) {
    std::uint16_t read = 0;
    if (text.size() != 2 || !read_pi("00" + text, read)) return false;
    value = read;
    return true;
}

// "0A,2A,11A": group types, all of version A.
inline bool read_sequence(const std::string& text, std::vector<int>& list) {
    list.clear();
    if (text.empty()) return true;
    for (const std::string& part : split(text, ',')) {
        int type = 0;
        if (part.size() < 2 || part.back() != 'A' || !read_number(part.substr(0, part.size() - 1), 0, 15, type) ||
            list.size() > kRdsMaxSequence) {
            return false;
        }
        list.push_back(type);
    }
    return true;
}

inline bool apply_key(RdsConfig& config, const std::string& key, const std::string& value) {
    int number = 0;
    if (key == "ptyn") { config.ptyn = value; return true; }
    if (key == "ecc") { config.ecc = -1; return value.empty() || read_byte(value, config.ecc); }
    if (key == "lic") { config.lic = -1; return value.empty() || read_byte(value, config.lic); }
    if (key == "long_ps") { config.long_ps = value; return true; }
    if (key == "rtplus_title") { config.rtplus_title = value; return true; }
    if (key == "rtplus_artist") { config.rtplus_artist = value; return true; }
    if (key == "sequence") return read_sequence(value, config.sequence);
    if (key == "pi") return read_pi(value, config.pi);
    if (key == "ps") { config.ps = value; return true; }
    if (key == "ps_mode") {
        config.scroll = value == "scroll";
        config.framed = value == "frames";
        return config.scroll || config.framed || value == "static";
    }
    if (key == "scroll_text") { config.scroll_text = value; return true; }
    if (key == "scroll_step") return read_number(value, -999, 999, config.scroll_step);
    if (key == "scroll_repeat") return read_number(value, -999, 999, config.scroll_repeat);
    if (key == "radiotext") { config.radio_text = value; return true; }
    if (key == "rt_ab") { config.keep_ab = value == "keep"; return value == "keep" || value == "change"; }
    if (key == "pty") {
        if (!read_number(value, 0, 255, number)) return false;
        config.pty = static_cast<std::uint8_t>(number);
        return true;
    }
    if (key == "tp") return read_flag(value, config.tp);
    if (key == "ta") return read_flag(value, config.ta);
    if (key == "music") return read_flag(value, config.music);
    if (key == "stereo") return read_flag(value, config.stereo);
    if (key == "artificial_head") return read_flag(value, config.artificial_head);
    if (key == "compressed") return read_flag(value, config.compressed);
    if (key == "dynamic_pty") return read_flag(value, config.dynamic_pty);
    if (key == "af") return read_frequencies(value, config.af);
    if (key == "clock") return read_flag(value, config.clock);
    if (key == "clock_offset") return read_number(value, -999, 999, config.clock_offset);
    return false;
}

inline bool apply_other_key(RdsOtherNetwork& other, const std::string& key, const std::string& value) {
    int number = 0;
    if (key == "eon.ps") { other.ps = value; return true; }
    if (key == "eon.tp") return read_flag(value, other.tp);
    if (key == "eon.ta") return read_flag(value, other.ta);
    if (key == "eon.pty") {
        if (!read_number(value, 0, 255, number)) return false;
        other.pty = static_cast<std::uint8_t>(number);
        return true;
    }
    if (key == "eon.af") return read_frequencies(value, other.af);
    if (key == "eon.map") return read_mapped(value, other.mapped);
    return false;
}

}  // namespace rds_detail

// Reads the text form. It does not validate: call rds_validate on the result.
inline RdsParseResult rds_parse(const std::string& text) {
    RdsParseResult result;
    if (text.size() > kRdsMaxFileBytes) return result;
    std::set<std::string> seen;
    std::set<std::string> seen_in_network;
    const std::vector<std::string> lines = rds_detail::split(text, '\n');
    bool header = false;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::string line = lines[i];
        if (!line.empty() && line.back() == '\r') line.pop_back();
        result.line = static_cast<int>(i) + 1;
        if (line.empty()) continue;
        if (!header) {
            if (line != "nexuswave-rds=1") return result;
            header = true;
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) return result;
        const std::string key = line.substr(0, equals);
        const std::string value = line.substr(equals + 1);
        auto& networks = result.config.other_networks;
        if (key == "eon.pi") {
            RdsOtherNetwork other;
            if (networks.size() >= kRdsMaxOtherNetworks || !rds_detail::read_pi(value, other.pi)) return result;
            networks.push_back(other);
            seen_in_network.clear();
        } else if (key.rfind("eon.", 0) == 0) {
            if (networks.empty() || !seen_in_network.insert(key).second ||
                !rds_detail::apply_other_key(networks.back(), key, value)) {
                return result;
            }
        } else if (key == "ps_frame") {
            // "repeat:text"; this key, and only this one, is repeated: one line for each name of the list.
            const std::size_t colon = value.find(':');
            RdsPsFrame frame;
            if (colon == std::string::npos || result.config.ps_frames.size() >= kRdsMaxPsFrames ||
                !rds_detail::read_number(value.substr(0, colon), 0, 999, frame.repeat)) {
                return result;
            }
            frame.text = value.substr(colon + 1);
            result.config.ps_frames.push_back(frame);
        } else if (!seen.insert(key).second || !rds_detail::apply_key(result.config, key, value)) {
            return result;
        }
    }
    result.ok = header;
    result.line = header ? 0 : 1;
    return result;
}

}  // namespace nexuswave::dsp
