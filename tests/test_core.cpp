// NEXUSWAVE-NODE-RDS - tests of the core.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>

#include "../core/rds_profile.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

int main() {
    CHECK(nexuswave::programme_service("NEXUS") == "NEXUS   ");
    CHECK(nexuswave::programme_service("LONGSTATIONNAME") == "LONGSTAT");
    CHECK(nexuswave::profile_sends(nexuswave::RdsProfile::kBasic, 0));
    CHECK(!nexuswave::profile_sends(nexuswave::RdsProfile::kBasic, 2));
    CHECK(nexuswave::profile_sends(nexuswave::RdsProfile::kFull, 4));
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
