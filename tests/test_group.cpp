// NEXUSWAVE-NODE-RDS - tests of block checkwords and group 0A.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdint>
#include <cstdio>
#include <string>

#include "../core/rds_group.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using nexuswave::PsSequencer;
using nexuswave::RdsGroup;
using nexuswave::RdsOffset;
using nexuswave::RdsStation;

static RdsStation make_station() {
    RdsStation station;
    station.pi = 0x1234;
    station.ps = "NEXUSWAV";
    return station;
}

static void test_known_vectors() {
    // Values computed with an independent implementation of the same division, not taken from a receiver.
    CHECK(nexuswave::rds_encode_block(0x0000, RdsOffset::kA) == 0x0FCU);
    CHECK(nexuswave::rds_encode_block(0x1234, RdsOffset::kA) == 0x48D06AU);
    const RdsGroup group = nexuswave::rds_group_0a(make_station(), 0);
    CHECK(group.blocks[0] == 0x48D06AU);
    CHECK(group.blocks[1] == 0x229BU);
    CHECK(group.blocks[2] == 0x38335E9U);
    CHECK(group.blocks[3] == 0x1391411U);
    CHECK(nexuswave::rds_group_0a(make_station(), 3).blocks[3] == 0x1055828U);
}

static void test_blocks_are_valid_only_in_their_position() {
    const RdsOffset all[5] = {RdsOffset::kA, RdsOffset::kB, RdsOffset::kC, RdsOffset::kCPrime, RdsOffset::kD};
    for (std::uint32_t info = 0; info < 0x10000U; info += 0x0111U) {
        for (const RdsOffset offset : all) {
            const std::uint32_t block = nexuswave::rds_encode_block(static_cast<std::uint16_t>(info), offset);
            CHECK(block < (1U << 26));
            CHECK((block >> 10) == info);
            for (const RdsOffset other : all) {
                CHECK(nexuswave::rds_block_valid(block, other) == (other == offset));
            }
        }
    }
}

static void test_single_bit_errors_are_detected() {
    const std::uint32_t block = nexuswave::rds_encode_block(0xBEEF, RdsOffset::kB);
    CHECK(nexuswave::rds_block_valid(block, RdsOffset::kB));
    for (int bit = 0; bit < 26; ++bit) {
        CHECK(!nexuswave::rds_block_valid(block ^ (1U << bit), RdsOffset::kB));
    }
}

static void test_bursts_up_to_ten_bits_are_detected() {
    const std::uint32_t block = nexuswave::rds_encode_block(0x5A5A, RdsOffset::kD);
    for (int length = 1; length <= 10; ++length) {
        for (int start = 0; start + length <= 26; ++start) {
            const std::uint32_t burst = ((1U << length) - 1U) << start;
            CHECK(!nexuswave::rds_block_valid(block ^ burst, RdsOffset::kD));
        }
    }
}

static void test_group_fields() {
    RdsStation station = make_station();
    station.pty = 10;
    station.tp = true;
    station.ta = true;
    station.music = false;
    station.di = 0x4;  // bit 2, sent with segment 1
    const RdsGroup group = nexuswave::rds_group_0a(station, 1);
    const std::uint16_t b = group.info[1];
    CHECK((b >> 12) == 0);                 // group type 0
    CHECK(((b >> 11) & 1) == 0);           // version A
    CHECK(((b >> 10) & 1) == 1);           // TP
    CHECK(((b >> 5) & 0x1F) == 10);        // PTY
    CHECK(((b >> 4) & 1) == 1);            // TA
    CHECK(((b >> 3) & 1) == 0);            // speech
    CHECK(((b >> 2) & 1) == 1);            // decoder identification bit of this segment
    CHECK((b & 3) == 1);                   // segment address
    CHECK(group.info[3] == ((static_cast<std::uint16_t>('X') << 8) | 'U'));
    CHECK(nexuswave::rds_group_0a(station, 0).info[1] != b);
}

static void test_every_block_of_a_group_is_valid() {
    const RdsOffset offsets[4] = {RdsOffset::kA, RdsOffset::kB, RdsOffset::kC, RdsOffset::kD};
    for (int segment = 0; segment < 4; ++segment) {
        const RdsGroup group = nexuswave::rds_group_0a(make_station(), segment);
        for (int i = 0; i < 4; ++i) {
            CHECK(nexuswave::rds_block_valid(group.blocks[i], offsets[i]));
        }
    }
}

static void test_segment_wraps() {
    CHECK(nexuswave::rds_group_0a(make_station(), 4).segment == 0);
    CHECK(nexuswave::rds_group_0a(make_station(), 5).segment == 1);
}

static void test_short_name_is_padded() {
    RdsStation station = make_station();
    station.ps = "AB";
    const RdsGroup last = nexuswave::rds_group_0a(station, 3);
    CHECK(last.info[3] == ((static_cast<std::uint16_t>(' ') << 8) | ' '));
}

static void test_bits() {
    const RdsGroup group = nexuswave::rds_group_0a(make_station(), 0);
    const auto bits = nexuswave::rds_group_bits(group);
    CHECK(bits.size() == 104);
    for (int block = 0; block < 4; ++block) {
        std::uint32_t value = 0;
        for (int bit = 0; bit < 26; ++bit) {
            value = (value << 1) | bits[static_cast<std::size_t>(block * 26 + bit)];
        }
        CHECK(value == group.blocks[block]);
    }
    // PI 0x1234 is sent most significant bit first: 0001 0010 0011 0100.
    const std::uint8_t expected[16] = {0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 0, 0};
    for (int i = 0; i < 16; ++i) {
        CHECK(bits[static_cast<std::size_t>(i)] == expected[i]);
    }
}

static void test_sequencer_cycles_and_rebuilds_the_name() {
    PsSequencer sequencer(make_station());
    std::string name(8, '?');
    for (int expected = 0; expected < 4; ++expected) {
        CHECK(sequencer.next_segment() == expected);
        const RdsGroup group = sequencer.next();
        CHECK(group.segment == expected);
        name[static_cast<std::size_t>(2 * group.segment)] = static_cast<char>(group.info[3] >> 8);
        name[static_cast<std::size_t>(2 * group.segment + 1)] = static_cast<char>(group.info[3] & 0xFF);
    }
    CHECK(name == "NEXUSWAV");
    CHECK(sequencer.next_segment() == 0);
}

static void test_name_change_waits_for_the_next_cycle() {
    PsSequencer sequencer(make_station());
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('N') << 8) | 'E'));
    RdsStation changed = make_station();
    changed.ps = "OTHERNAM";
    sequencer.set_station(changed);
    // The three remaining segments still belong to the old name.
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('X') << 8) | 'U'));
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('S') << 8) | 'W'));
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('A') << 8) | 'V'));
    // The next cycle starts with the new name.
    CHECK(sequencer.next().info[3] == ((static_cast<std::uint16_t>('O') << 8) | 'T'));
}

int main() {
    test_known_vectors();
    test_blocks_are_valid_only_in_their_position();
    test_single_bit_errors_are_detected();
    test_bursts_up_to_ten_bits_are_detected();
    test_group_fields();
    test_every_block_of_a_group_is_valid();
    test_segment_wraps();
    test_short_name_is_padded();
    test_bits();
    test_sequencer_cycles_and_rebuilds_the_name();
    test_name_change_waits_for_the_next_cycle();
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
