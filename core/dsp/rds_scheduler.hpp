// NEXUSWAVE-AUDIO-DSP - the RDS engine of the project: it keeps the settings of the station and says which group goes next.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// Produces groups only: nothing here transmits. Host simulation only.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "rds_config.hpp"
#include "rds_encoder.hpp"
#include "rds_group.hpp"
#include "rds_profile.hpp"

namespace nexuswave::dsp {

constexpr int kRds14bRepeats = 4;  // groups 14B sent when the announcement of another network changes

// Rotates 0A, 2A, 0A and a fourth slot. That slot takes in turn what there is to say among: the other networks (14A),
// or RadioText again when there is none, the programme type name (10A), the country and language codes (1A), the long
// name (15A) and RadioText Plus (11A, with a 3A before every eighth). A slot with nothing to say becomes 0A, so half of
// the groups or more are 0A. A sequence in the settings replaces that rotation. Clock time goes first when a new minute
// begins. No group at all until valid settings have been accepted.
class RdsScheduler {
public:
    explicit RdsScheduler(RdsProfile profile = RdsProfile::kBasic) : profile_(profile) {}

    // Accepts the settings only when they are valid; otherwise the ones in use stay and the broken rules are returned.
    std::vector<std::string> set_config(const RdsConfig& config) {
        std::vector<std::string> errors = rds_validate(config);
        if (!errors.empty()) return errors;

        std::string text;
        rds_encode_text(config.radio_text, text);
        text = rds_radiotext_data(text);
        if (text != text_) {
            // A new message flips the flag, so receivers clear what they had.
            if (configured_ && !config.keep_ab) ab_ = !ab_;
            text_ = text;
            text_segment_ = 0;
        }

        if (configured_) {
            for (const RdsOtherNetwork& other : config.other_networks) {
                for (const RdsOtherNetwork& before : config_.other_networks) {
                    if (before.pi == other.pi && before.ta != other.ta) {
                        for (int i = 0; i < kRds14bRepeats; ++i) urgent_.push_back(other);
                    }
                }
            }
        }

        std::string type_name;
        rds_encode_text(config.ptyn, type_name);
        if (!type_name.empty()) type_name = programme_service(type_name);
        if (type_name != ptyn_) {
            if (configured_) ptyn_ab_ = !ptyn_ab_;
            ptyn_ = type_name;
            ptyn_segment_ = 0;
        }

        // The tags point into the RadioText as it is sent. A new item flips the toggle bit.
        std::string title;
        std::string artist;
        rds_encode_text(config.rtplus_title, title);
        rds_encode_text(config.rtplus_artist, artist);
        const std::string item = title + '\n' + artist;
        if (item != item_) {
            if (configured_) toggle_ = !toggle_;
            item_ = item;
        }
        tags_ = rds_tags(text_, title, artist);

        const std::string long_name = rds_long_ps_data(config.long_ps);
        if (long_name != long_ps_) {
            long_ps_ = long_name;
            long_segment_ = 0;
        }

        codes_.clear();
        if (config.ecc >= 0) codes_.emplace_back(0U, static_cast<unsigned>(config.ecc));
        if (config.lic >= 0) codes_.emplace_back(3U, static_cast<unsigned>(config.lic));
        code_at_ = 0;

        std::string name;
        rds_encode_text(config.scroll ? config.scroll_text : config.ps, name);
        std::vector<std::string> frames = config.scroll ? rds_scroll_frames(name, config.scroll_step)
                                                        : std::vector<std::string>{programme_service(name)};
        std::vector<int> repeats(frames.size(), config.scroll_repeat);
        if (config.framed) {
            frames.clear();
            repeats.clear();
            for (const RdsPsFrame& frame : config.ps_frames) {
                std::string codes;
                rds_encode_text(frame.text, codes);
                frames.push_back(programme_service(codes));
                repeats.push_back(frame.repeat);
            }
        }
        // Compared with what is about to go on air, so that a change taken back before it started is taken back too.
        if (frames != (frames_changed_ ? next_frames_ : frames_) ||
            repeats != (frames_changed_ ? next_repeats_ : repeats_)) {
            next_frames_ = std::move(frames);
            next_repeats_ = std::move(repeats);
            frames_changed_ = true;
        }

        config_ = config;
        // Without clock time the minute is not followed: an old one would look like a minute that just began.
        if (!config_.clock) minute_.reset();
        eon_.clear();
        for (std::size_t n = 0; n < config_.other_networks.size(); ++n) {
            for (const auto& variant : rds_eon_variants(config_.other_networks[n])) eon_.push_back({n, variant});
        }
        eon_at_ = 0;
        af_ = rds_af_pairs(config_.af);
        af_at_ = 0;
        configured_ = true;
        return errors;
    }

    // True once valid settings have been accepted: before that there is no group to send.
    bool configured() const { return configured_; }

    // The settings in use.
    const RdsConfig& config() const { return config_; }

    // Forgets the settings: nothing is sent until new ones are accepted.
    void clear() {
        const bool stereo = signal_stereo_;
        *this = RdsScheduler(profile_);
        signal_stereo_ = stereo;
    }

    // Whoever modulates says whether the signal is stereo: a mono one never announces the stereo bit.
    void set_signal_stereo(bool stereo) { signal_stereo_ = stereo; }

    // The next group. utc_seconds is the time now, in seconds since 1970-01-01 UTC, or nothing when it is not known.
    std::optional<RdsGroup> next(std::optional<std::uint64_t> utc_seconds = std::nullopt) {
        if (!configured_) return std::nullopt;

        // Without the time the minute is not followed: when it comes back, the next group 4A waits for a new minute.
        if (!utc_seconds.has_value()) minute_.reset();
        if (config_.clock && profile_sends(profile_, 4) && utc_seconds.has_value()) {
            const std::uint64_t minute = *utc_seconds / 60U;
            // Sent only when the minute is seen to change, so the time it carries is the one that just began.
            const bool edge = minute_.has_value() && *minute_ != minute;
            minute_ = minute;
            if (edge) {
                return rds_group_4a(config_.pi, config_.tp, config_.pty, *utc_seconds, config_.clock_offset);
            }
        }

        if (!urgent_.empty() && profile_sends(profile_, 14)) {
            const RdsOtherNetwork other = urgent_.front();
            urgent_.pop_front();
            return rds_group_14b(config_, other);
        }

        if (!config_.sequence.empty()) {
            const int type = config_.sequence[sequence_at_ % config_.sequence.size()];
            sequence_at_ = (sequence_at_ + 1) % config_.sequence.size();
            const std::optional<RdsGroup> group = type == 0 ? std::nullopt : group_of(type);
            return group.has_value() ? *group : name_group();
        }

        const int slot = slot_;
        slot_ = (slot_ + 1) & 3;
        std::optional<RdsGroup> group;
        if (slot == 1) {
            group = group_of(2);
        } else if (slot == 3) {
            group = extra_group();
        }
        return group.has_value() ? *group : name_group();
    }

private:
    // The group of that type (version A), or nothing when the settings or the profile have none to send.
    std::optional<RdsGroup> group_of(int type) {
        if (!profile_sends(profile_, type)) return std::nullopt;
        const std::uint16_t pi = config_.pi;
        const bool tp = config_.tp;
        const std::uint8_t pty = config_.pty;
        if (type == 1 && !codes_.empty()) {
            const auto& code = codes_[code_at_];
            code_at_ = (code_at_ + 1) % codes_.size();
            return rds_group_1a(pi, tp, pty, code.first, code.second);
        }
        if (type == 2 && !text_.empty()) {
            const int segments = static_cast<int>(text_.size() / 4);
            const RdsGroup group = rds_group_2a(pi, tp, pty, ab_, text_, text_segment_);
            text_segment_ = (text_segment_ + 1) % segments;
            return group;
        }
        if (type == 3 && tags_.first.type != 0) return rds_group_3a_rtplus(pi, tp, pty);
        if (type == 10 && !ptyn_.empty()) {
            const RdsGroup group = rds_group_10a(pi, tp, pty, ptyn_ab_, ptyn_, ptyn_segment_);
            ptyn_segment_ ^= 1;
            return group;
        }
        if (type == 11 && tags_.first.type != 0) {
            return rds_group_11a_rtplus(pi, tp, pty, toggle_, tags_.first, tags_.second);
        }
        if (type == 14 && !eon_.empty()) {
            const auto& entry = eon_[eon_at_];
            eon_at_ = (eon_at_ + 1) % eon_.size();
            return rds_group_14a(config_, config_.other_networks[entry.first], entry.second.first, entry.second.second);
        }
        if (type == 15 && !long_ps_.empty()) {
            const int segments = static_cast<int>(long_ps_.size() / 4);
            const RdsGroup group = rds_group_15a(pi, tp, pty, long_ps_, long_segment_);
            long_segment_ = (long_segment_ + 1) % segments;
            return group;
        }
        return std::nullopt;
    }

    // What the fourth slot sends now: each kind that has something to say, in turn.
    std::optional<RdsGroup> extra_group() {
        const bool networks = profile_sends(profile_, 14) && !eon_.empty();
        const int kinds[] = {networks ? 14 : 2, 10, 1, 15, 11};
        constexpr int count = 5;
        for (int tried = 0; tried < count; ++tried) {
            int type = kinds[extra_at_];
            extra_at_ = (extra_at_ + 1) % count;
            // Receivers need to know where the tags are: a 3A comes before the first 11A and before every eighth.
            if (type == 11 && tags_.first.type != 0 && profile_sends(profile_, 11) && plus_sent_++ % 8 == 0) type = 3;
            const std::optional<RdsGroup> group = group_of(type);
            if (group.has_value()) return group;
        }
        return std::nullopt;
    }

    // Group 0A. A new name, and the next frame of a scrolling one, begin only with segment 0.
    RdsGroup name_group() {
        if (segment_ == 0) {
            if (frames_changed_) {
                frames_ = next_frames_;
                repeats_ = next_repeats_;
                frames_changed_ = false;
                frame_ = 0;
                sent_ = 0;
            } else if (frames_.size() > 1 && sent_ >= repeats_[frame_]) {
                frame_ = (frame_ + 1) % frames_.size();
                sent_ = 0;
            }
        }
        RdsStation station;
        station.pi = config_.pi;
        station.ps = frames_[frame_];
        station.pty = config_.pty;
        station.tp = config_.tp;
        station.ta = config_.ta;
        station.music = config_.music;
        station.di = static_cast<std::uint8_t>((config_.dynamic_pty ? 8U : 0U) | (config_.compressed ? 4U : 0U) |
                                               (config_.artificial_head ? 2U : 0U) | (config_.stereo && signal_stereo_ ? 1U : 0U));
        const RdsGroup group = rds_group_0a(station, segment_, af_[af_at_]);
        af_at_ = (af_at_ + 1) % af_.size();
        segment_ = (segment_ + 1) & 3;
        if (segment_ == 0) ++sent_;
        return group;
    }

    RdsProfile profile_;
    RdsConfig config_;
    bool configured_ = false;
    bool signal_stereo_ = true;

    std::vector<std::string> frames_;
    std::vector<std::string> next_frames_;
    std::vector<int> repeats_;       // of each frame of frames_
    std::vector<int> next_repeats_;
    bool frames_changed_ = false;
    std::size_t frame_ = 0;
    int sent_ = 0;
    int segment_ = 0;

    std::vector<std::uint16_t> af_;
    std::size_t af_at_ = 0;

    std::string text_;
    int text_segment_ = 0;
    bool ab_ = false;

    std::string ptyn_;
    int ptyn_segment_ = 0;
    bool ptyn_ab_ = false;
    std::string item_;
    std::pair<RdsTag, RdsTag> tags_;
    bool toggle_ = false;
    unsigned plus_sent_ = 0;
    std::string long_ps_;
    int long_segment_ = 0;
    std::vector<std::pair<unsigned, unsigned>> codes_;  // variant and value of the 1A groups
    std::size_t code_at_ = 0;
    std::size_t extra_at_ = 0;
    std::size_t sequence_at_ = 0;

    std::vector<std::pair<std::size_t, std::pair<unsigned, std::uint16_t>>> eon_;
    std::size_t eon_at_ = 0;
    std::deque<RdsOtherNetwork> urgent_;

    std::optional<std::uint64_t> minute_;
    int slot_ = 0;
};

}  // namespace nexuswave::dsp
