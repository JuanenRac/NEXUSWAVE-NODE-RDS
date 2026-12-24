// NEXUSWAVE-NODE-RDS - the settings arrive as the order rds.apply and then the TCP inputs of the node, over the loopback.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <string>
#include <vector>

#include "../core/dsp/rds_sockets.hpp"
#include "../core/rds_link_app.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using namespace nexuswave;

struct MemoryStore : RdsStore {
    std::string text;
    bool load(std::string& out) override {
        out = text;
        return !text.empty();
    }
    bool save(const std::string& value) override {
        text = value;
        return true;
    }
};

static int connect_to(int port) {
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<std::uint16_t>(port));
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(fd, reinterpret_cast<const sockaddr*>(&address), sizeof address) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int main() {
    MemoryStore store;
    RdsScheduler scheduler(RdsProfile::kFull);
    RdsLive live(scheduler);
    RdsOrders orders(live, store);
    RdsLinkApp app(orders, &scheduler);
    RdsInputServer server("127.0.0.1");
    const auto poll = [&] {
        for (int i = 0; i < 20; ++i) server.poll(live, app.guard(), 5);
    };
    const std::string station = "nexuswave-rds=1\npi=E2C1\nps=NEXUS FM\n";
    const std::string uecp_port = "47811";
    const std::string text_port = "47812";

    // Off from the factory: nothing listens.
    CHECK(orders.handle({"rds.apply", station, 1}).back().result == "done");
    poll();
    CHECK(server.uecp_port() == 0 && server.now_playing_port() == 0);

    const std::string on = station + "uecp=1\nuecp_port=" + uecp_port + "\nnow_playing=1\nnow_playing_port=" + text_port + "\n";
    CHECK(orders.handle({"rds.apply", on, 1}).back().result == "done");
    poll();
    CHECK(server.uecp_port() == 47811 && server.now_playing_port() == 47812);

    const int uecp = connect_to(47811);
    const int text = connect_to(47812);
    CHECK(uecp >= 0 && text >= 0);
    poll();
    const std::vector<std::uint8_t> frame = uecp_frame({kUecpPs, 0, 0, 'D', 'I', 'R', 'E', 'C', 'T', 'O', ' '});
    CHECK(send(uecp, frame.data(), frame.size(), 0) == static_cast<ssize_t>(frame.size()));
    const std::string line = "Carlos Gardel - Volver\n";
    CHECK(send(text, line.data(), line.size(), 0) == static_cast<ssize_t>(line.size()));
    poll();
    CHECK(scheduler.config().ps == "DIRECTO");
    CHECK(scheduler.config().radio_text == "Carlos Gardel - Volver");
    // The last line of a connection that closes without ending it.
    CHECK(send(text, "Otra", 4, 0) == 4);
    close(text);
    poll();
    CHECK(scheduler.config().radio_text == "Otra");
    close(uecp);

    // Only the address allowed may connect: this one is not it, so what it sends does nothing.
    CHECK(orders.handle({"rds.apply", on + "uecp_allow=10.1.2.3\n", 1}).back().result == "done");
    poll();
    const int stranger = connect_to(47811);
    poll();
    send(stranger, frame.data(), frame.size(), MSG_NOSIGNAL);
    poll();
    CHECK(scheduler.config().ps == "NEXUS FM");
    close(stranger);

    // Switched off again: the ports close.
    CHECK(orders.handle({"rds.apply", station, 1}).back().result == "done");
    poll();
    CHECK(server.uecp_port() == 0 && server.now_playing_port() == 0);

    PanelView view;
    CHECK(app.panel_view(view) && !view.readings.empty());
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
