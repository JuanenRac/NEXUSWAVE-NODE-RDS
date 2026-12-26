// NEXUSWAVE-NODE-RDS - the sources read over the loopback of a PC and from a file.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>
#include <string>
#include <thread>

#include "../core/rds_sources_net.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

using namespace nexuswave;

// A server of one connection that reads what is asked (when asked), answers and closes.
struct Server {
    int listener = -1;
    int port = 0;
    std::thread thread;

    Server(const std::string& answer, bool reads_request) {
        listener = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        socklen_t length = sizeof address;
        if (bind(listener, reinterpret_cast<const sockaddr*>(&address), length) != 0 || listen(listener, 1) != 0 ||
            getsockname(listener, reinterpret_cast<sockaddr*>(&address), &length) != 0) {
            return;
        }
        port = ntohs(address.sin_port);
        const int fd = listener;
        thread = std::thread([fd, answer, reads_request] {
            const int client = accept(fd, nullptr, nullptr);
            if (client < 0) return;
            char data[1024];
            if (reads_request && recv(client, data, sizeof data, 0) <= 0) {
                close(client);
                return;
            }
            if (send(client, answer.data(), answer.size(), MSG_NOSIGNAL) < 0) std::printf("send failed\n");
            close(client);
        });
    }
    ~Server() {
        if (thread.joinable()) thread.join();
        close(listener);
    }
};

int main() {
    RdsSocketFetcher fetcher(".", 1000, 2000);
    RdsSourceValue value;
    bool changed = false;
    RdsSourceConfig config;
    {
        Server server("HTTP/1.0 200 OK\r\nContent-Length: 9\r\n\r\nAna - Sol", true);
        config.type = "http";
        config.address = "http://127.0.0.1:" + std::to_string(server.port) + "/now";
        CHECK(rds_source_fetch(config, fetcher, value, changed).empty() && value.artist == "Ana" && value.title == "Sol");
    }
    {
        Server server("Luz\tMar\n", false);
        config.type = "tcp";
        config.address = "127.0.0.1:" + std::to_string(server.port);
        CHECK(rds_source_fetch(config, fetcher, value, changed).empty() && value.artist == "Luz" && value.title == "Mar");
    }
    {
        std::string block = "StreamTitle='Ana - Luna';";
        block.resize(32, '\0');
        Server server("ICY 200 OK\r\nicy-metaint:4\r\n\r\nAUDI\x02" + block, true);
        config.type = "icy";
        config.address = "http://127.0.0.1:" + std::to_string(server.port) + "/live";
        CHECK(rds_source_fetch(config, fetcher, value, changed).empty() && changed && value.title == "Luna");
    }
    {
        // More than the limit is refused.
        Server server("HTTP/1.0 200 OK\r\n\r\n" + std::string(kRdsSourceHttpMax + 1, 'x'), true);
        config.type = "http";
        config.address = "http://127.0.0.1:" + std::to_string(server.port) + "/big";
        CHECK(rds_source_fetch(config, fetcher, value, changed) == "too_long");
    }
    config.address = "http://127.0.0.1:1/none";
    CHECK(rds_source_fetch(config, fetcher, value, changed) == "no_connection");

    const char* name = "rds_source_test.txt";
    std::ofstream(name) << "Ana - Sol\n";
    config.type = "file";
    config.address = name;
    CHECK(rds_source_fetch(config, fetcher, value, changed).empty() && value.title == "Sol");
    std::remove(name);
    CHECK(rds_source_fetch(config, fetcher, value, changed) == "file_missing");
    RdsSocketFetcher no_folder;
    CHECK(rds_source_fetch(config, no_folder, value, changed) == "file_unsupported");

    if (failures == 0) std::printf("OK\n");
    return failures == 0 ? 0 : 1;
}
