// NEXUSWAVE-NODE-RDS - firmware entry point: the common base and the RDS settings that come from the server.
// The subcarrier is not generated on the chip yet.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include "nexuswave_platform.hpp"
#include "rds_link.hpp"

extern "C" void app_main(void) {
    nexuswave::esp::add_rds_commands();  // before the console starts
    nexuswave::esp::start_rds_link(nexuswave::esp::start_node("nexuswave-node-rds"));
}
