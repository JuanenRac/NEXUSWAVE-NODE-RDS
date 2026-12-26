// NEXUSWAVE-NODE-RDS - the RDS settings on the chip, as part of the MQTT link of the common base. Not yet run on a board.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include "node_link.hpp"

namespace nexuswave::esp {

// Puts the kept RDS settings in use and gives what takes new ones from the server. It lives as long as the node.
NodeApp* rds_app();

// Starts the task of the timetable and of the two TCP inputs (UECP and "now playing"), and that of the RadioText source. Call it once, after the network
// has been started. The ports are open only while the settings switch their input on.
void start_rds_inputs();

}  // namespace nexuswave::esp
