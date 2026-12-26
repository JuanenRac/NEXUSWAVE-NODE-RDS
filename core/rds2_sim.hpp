// NEXUSWAVE-NODE-RDS - additional RDS carriers (66.5, 71.25 and 76 kHz, as RDS2 places them) in simulation.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Evidence: simulator. Each carrier takes the 1187.5 bit/s, shaped and differential bit stream of the 57 kHz one; here
// it is generated and received in floating point. Nothing is put on air, no receiver has tried it and no conformity is
// claimed. The groups that carry a file are a format of this project, not the file transfer of IEC 62106 RDS2.
// Off from the factory and off again at every start.

#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "dsp/rds_modulator.hpp"
#include "rds_engine.hpp"

namespace nexuswave {

constexpr double kRds2SampleRate = 228000.0;  // 12 times the pilot
constexpr std::size_t kRds2BitSamples = 192;  // 1187.5 bit/s exactly
constexpr std::array<double, 3> kRds2Carriers = {66500.0, 71250.0, 76000.0};
constexpr double kRds2MainCarrier = 57000.0;
constexpr double kRds2StreamMaxKhz = 3.5;  // peak deviation of one additional carrier
constexpr double kRds2TotalMaxKhz = 7.5;   // peak deviation of all the RDS carriers together
constexpr std::size_t kRds2FileMax = 4096;
constexpr std::uint16_t kRds2FileMark = 0x4E58;

struct Rds2Plan {
    bool on = false;
    double main_khz = 2.0;  // of the 57 kHz carrier, only for the total
    std::array<double, 3> level_khz = {1.5, 1.5, 1.5};  // 0 leaves a carrier out

    double total_khz() const {
        double total = main_khz;
        if (on) {
            for (const double level : level_khz) total += level;
        }
        return total;
    }
};

// Empty when the plan fits.
inline std::string rds2_check(const Rds2Plan& plan) {
    if (!(plan.main_khz >= 0.0 && plan.main_khz <= kRds2TotalMaxKhz)) return "level_invalid";
    for (const double level : plan.level_khz) {
        if (!(level >= 0.0 && level <= kRds2StreamMaxKhz)) return "level_invalid";
    }
    return plan.total_khz() <= kRds2TotalMaxKhz + 1.0e-9 ? "" : "total_too_high";
}

namespace rds2_detail {

constexpr std::size_t kSpan = 9 * kRds2BitSamples;  // a symbol lasts 4.5 bits to each side
constexpr double kTwoPi = 6.28318530717958647692;

inline std::vector<double> symbol_table() {
    std::vector<double> table(kSpan);
    for (std::size_t i = 0; i < kSpan; ++i) {
        table[i] = dsp::rds_symbol(static_cast<double>(i) / kRds2BitSamples - 4.5);
    }
    // Scaled so that no run of bits goes beyond -1 and 1.
    double peak = 0.0;
    for (std::size_t i = 0; i < kRds2BitSamples; ++i) {
        double sum = 0.0;
        for (std::size_t at = i; at < kSpan; at += kRds2BitSamples) sum += std::fabs(table[at]);
        if (sum > peak) peak = sum;
    }
    for (double& value : table) value /= peak;
    return table;
}

}  // namespace rds2_detail

// The samples that bits take.
inline std::size_t rds2_samples(std::size_t bits) { return bits == 0 ? 0 : (bits - 1) * kRds2BitSamples + rds2_detail::kSpan; }

// Adds to signal (in kHz of deviation) the carrier with these bits.
inline void rds2_add_carrier(std::vector<double>& signal, double carrier_hz, double level_khz,
                             const std::vector<std::uint8_t>& bits) {
    if (signal.size() < rds2_samples(bits.size())) signal.resize(rds2_samples(bits.size()), 0.0);
    const std::vector<double> table = rds2_detail::symbol_table();
    std::vector<double> baseband(rds2_samples(bits.size()), 0.0);
    unsigned differential = 0;
    for (std::size_t k = 0; k < bits.size(); ++k) {
        differential ^= bits[k] & 1U;
        const double sign = differential != 0 ? 1.0 : -1.0;
        for (std::size_t i = 0; i < rds2_detail::kSpan; ++i) baseband[k * kRds2BitSamples + i] += sign * table[i];
    }
    for (std::size_t n = 0; n < baseband.size(); ++n) {
        const double phase = std::fmod(carrier_hz * static_cast<double>(n) / kRds2SampleRate, 1.0);
        signal[n] += level_khz * baseband[n] * std::cos(rds2_detail::kTwoPi * phase);
    }
}

// A coherent receiver of one carrier: the first count bits of the signal.
inline std::vector<std::uint8_t> rds2_receive(const std::vector<double>& signal, double carrier_hz, std::size_t count) {
    const std::vector<double> table = rds2_detail::symbol_table();
    std::vector<std::uint8_t> bits;
    unsigned before = 0;
    for (std::size_t k = 0; k < count && k * kRds2BitSamples + rds2_detail::kSpan <= signal.size(); ++k) {
        double sum = 0.0;
        for (std::size_t i = 0; i < rds2_detail::kSpan; ++i) {
            const std::size_t n = k * kRds2BitSamples + i;
            const double phase = std::fmod(carrier_hz * static_cast<double>(n) / kRds2SampleRate, 1.0);
            sum += signal[n] * std::cos(rds2_detail::kTwoPi * phase) * table[i];
        }
        const unsigned differential = sum > 0.0 ? 1U : 0U;
        bits.push_back(static_cast<std::uint8_t>(differential ^ before));
        before = differential;
    }
    return bits;
}

inline double rds2_peak_khz(const std::vector<double>& signal) {
    double peak = 0.0;
    for (const double value : signal) {
        if (std::fabs(value) > peak) peak = std::fabs(value);
    }
    return peak;
}

inline void rds2_add_bits(std::vector<std::uint8_t>& bits, const std::array<std::uint16_t, 4>& words) {
    const RdsOffset offsets[4] = {RdsOffset::kA, RdsOffset::kB, RdsOffset::kC, RdsOffset::kD};
    for (int b = 0; b < 4; ++b) {
        const std::uint32_t block = rds_encode_block(words[static_cast<std::size_t>(b)], offsets[b]);
        for (int i = 25; i >= 0; --i) bits.push_back(static_cast<std::uint8_t>((block >> i) & 1U));
    }
}

// The groups found in a bit stream: every place where the four blocks of a group are right.
inline std::vector<std::array<std::uint16_t, 4>> rds2_groups(const std::vector<std::uint8_t>& bits) {
    const RdsOffset offsets[4] = {RdsOffset::kA, RdsOffset::kB, RdsOffset::kC, RdsOffset::kD};
    std::vector<std::array<std::uint16_t, 4>> groups;
    for (std::size_t at = 0; at + kRdsBitsPerGroup <= bits.size();) {
        std::array<std::uint16_t, 4> words{};
        bool good = true;
        for (std::size_t b = 0; good && b < 4; ++b) {
            std::uint32_t block = 0;
            for (std::size_t i = 0; i < 26; ++i) block = (block << 1) | (bits[at + b * 26 + i] & 1U);
            good = rds_block_valid(block, offsets[b]);
            words[b] = static_cast<std::uint16_t>(block >> 10);
        }
        if (good) groups.push_back(words);
        at += good ? kRdsBitsPerGroup : 1;
    }
    return groups;
}

// CRC-16 with polynomial 0x1021 and start 0xFFFF.
inline std::uint16_t rds2_crc(const std::string& data) {
    std::uint16_t crc = 0xFFFF;
    for (const char c : data) {
        crc = static_cast<std::uint16_t>(crc ^ (static_cast<unsigned char>(c) << 8));
        for (int i = 0; i < 8; ++i) crc = static_cast<std::uint16_t>((crc & 0x8000) != 0 ? (crc << 1) ^ 0x1021 : crc << 1);
    }
    return crc;
}

// The bits that carry a file (a station logo): a header group (length and CRC) and six bytes in each group after it.
// Empty when the file is empty or longer than kRds2FileMax.
inline std::vector<std::uint8_t> rds2_file_bits(const std::string& data) {
    std::vector<std::uint8_t> bits;
    if (data.empty() || data.size() > kRds2FileMax) return bits;
    rds2_add_bits(bits, {0xFFFF, static_cast<std::uint16_t>(data.size()), rds2_crc(data), kRds2FileMark});
    for (std::size_t at = 0; at < data.size(); at += 6) {
        std::array<std::uint16_t, 4> words = {static_cast<std::uint16_t>(at / 6), 0, 0, 0};
        for (std::size_t i = 0; i < 6 && at + i < data.size(); ++i) {
            words[1 + i / 2] = static_cast<std::uint16_t>(words[1 + i / 2] |
                                                          (static_cast<unsigned char>(data[at + i]) << (i % 2 == 0 ? 8 : 0)));
        }
        rds2_add_bits(bits, words);
    }
    return bits;
}

// The file of those groups, or nothing while a part is missing or the CRC is wrong.
inline std::optional<std::string> rds2_file(const std::vector<std::array<std::uint16_t, 4>>& groups) {
    std::size_t length = 0;
    std::uint16_t crc = 0;
    for (const auto& group : groups) {
        if (group[0] == 0xFFFF && group[3] == kRds2FileMark) {
            length = group[1];
            crc = group[2];
        }
    }
    if (length == 0 || length > kRds2FileMax) return std::nullopt;
    std::string data(length, '\0');
    std::vector<bool> have((length + 5) / 6, false);
    for (const auto& group : groups) {
        const std::size_t index = group[0];
        if (index >= have.size()) continue;
        have[index] = true;
        for (std::size_t i = 0; i < 6 && index * 6 + i < length; ++i) {
            data[index * 6 + i] = static_cast<char>((group[1 + i / 2] >> (i % 2 == 0 ? 8 : 0)) & 0xFF);
        }
    }
    for (const bool one : have) {
        if (!one) return std::nullopt;
    }
    if (rds2_crc(data) != crc) return std::nullopt;
    return data;
}

// The plan of the node, changed on the serial port. The chip generates no carrier.
class Rds2Control {
public:
    Rds2Plan plan() {
        const std::lock_guard<std::mutex> lock(mutex_);
        return plan_;
    }

    // "rds2", "rds2 on|off" and "rds2 level <1|2|3> <kHz>" (0 leaves a carrier out).
    bool command(const std::string& line, std::string& answer) {
        if (line != "rds2" && line.rfind("rds2 ", 0) != 0) return false;
        const std::lock_guard<std::mutex> lock(mutex_);
        Rds2Plan next = plan_;
        const std::string word = line.size() > 5 ? line.substr(5) : std::string();
        if (word == "on" || word == "off") {
            next.on = word == "on";
        } else if (word.size() > 8 && word.compare(0, 6, "level ") == 0 && word[6] >= '1' && word[6] <= '3' && word[7] == ' ') {
            const std::optional<double> level = tenths(word.substr(8));
            if (!level) {
                answer = "not accepted: level_invalid";
                return true;
            }
            next.level_khz[static_cast<std::size_t>(word[6] - '1')] = *level;
        } else if (!word.empty()) {
            answer = "rds2 | rds2 on|off | rds2 level <1|2|3> <kHz>";
            return true;
        }
        const std::string refusal = rds2_check(next);
        if (!refusal.empty()) {
            answer = "not accepted: " + refusal;
            return true;
        }
        plan_ = next;
        answer = describe();
        return true;
    }

private:
    // "1.5": kHz with at most one decimal.
    static std::optional<double> tenths(const std::string& text) {
        const bool one = text.size() == 1 && text[0] >= '0' && text[0] <= '9';
        const bool two = text.size() == 3 && text[0] >= '0' && text[0] <= '9' && text[1] == '.' && text[2] >= '0' && text[2] <= '9';
        if (!one && !two) return std::nullopt;
        return (text[0] - '0') + (two ? (text[2] - '0') / 10.0 : 0.0);
    }

    std::string describe() const {
        char text[240];
        std::snprintf(text, sizeof text,
                      "rds2=%s (simulation: nothing is on air)\n66.5 kHz=%.1f\n71.25 kHz=%.1f\n76 kHz=%.1f\n"
                      "total with 57 kHz=%.1f of %.1f kHz",
                      plan_.on ? "on" : "off", plan_.level_khz[0], plan_.level_khz[1], plan_.level_khz[2], plan_.total_khz(),
                      kRds2TotalMaxKhz);
        return text;
    }

    std::mutex mutex_;
    Rds2Plan plan_;
};

}  // namespace nexuswave
