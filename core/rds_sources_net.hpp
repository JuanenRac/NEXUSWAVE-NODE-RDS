// NEXUSWAVE-NODE-RDS - reads a source of RadioText over BSD sockets (Linux and lwIP). Tried on a PC only.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <fstream>
#include <string>

#include "rds_sources.hpp"

namespace nexuswave {

class RdsSocketFetcher : public RdsSourceFetcher {
public:
    // folder: where the file source reads, on a PC. Empty (the node): there are no files to read.
    explicit RdsSocketFetcher(std::string folder = "", int connect_ms = 3000, int total_ms = 5000)
        : folder_(std::move(folder)), connect_ms_(connect_ms), total_ms_(total_ms) {}

    std::string exchange(const RdsEndpoint& to, const std::string& request, std::size_t maximum,
                         const std::function<bool(const std::string&)>& done, std::string& got) override {
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(total_ms_);
        const int fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0) return "no_socket";
        if (fd >= FD_SETSIZE) {
            ::close(fd);
            return "no_socket";
        }
        const std::string error = talk(fd, to, request, maximum, done, got, end);
        ::close(fd);
        return error;
    }

#ifndef ESP_PLATFORM
    std::string read_file(const std::string& name, std::size_t maximum, std::string& got) override {
        if (folder_.empty()) return "file_unsupported";
        const std::string path = folder_ + "/" + name;
        struct stat info{};
        // A link or a device could lead anywhere: only a plain file is read.
        if (lstat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode)) return "file_missing";
        std::ifstream file(path, std::ios::binary);
        if (!file) return "file_missing";
        std::string data(maximum + 1, '\0');
        file.read(&data[0], static_cast<std::streamsize>(data.size()));
        const std::size_t count = static_cast<std::size_t>(file.gcount());
        if (count > maximum) return "file_too_long";
        got = data.substr(0, count);
        return "";
    }
#endif

private:
    static bool wait(int fd, bool write, int ms) {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(fd, &set);
        timeval time{ms / 1000, (ms % 1000) * 1000};
        return select(fd + 1, write ? nullptr : &set, write ? &set : nullptr, nullptr, &time) > 0;
    }

    std::string talk(int fd, const RdsEndpoint& to, const std::string& request, std::size_t maximum,
                     const std::function<bool(const std::string&)>& done, std::string& got,
                     std::chrono::steady_clock::time_point end) {
        const auto left = [end]() {
            return static_cast<int>(
                std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now()).count());
        };
        const int flags = fcntl(fd, F_GETFL, 0);
        if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) return "no_socket";
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<std::uint16_t>(to.port));
        address.sin_addr.s_addr = htonl(to.address);
        if (connect(fd, reinterpret_cast<const sockaddr*>(&address), sizeof address) != 0) {
            if (errno != EINPROGRESS || !wait(fd, true, connect_ms_)) return "no_connection";
            int error = 0;
            socklen_t length = sizeof error;
            if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &length) != 0 || error != 0) return "no_connection";
        }
        for (std::size_t sent = 0; sent < request.size();) {
            if (left() <= 0 || !wait(fd, true, left())) return "timeout";
            const auto count = send(fd, request.data() + sent, request.size() - sent, MSG_NOSIGNAL);
            if (count <= 0) return "no_connection";
            sent += static_cast<std::size_t>(count);
        }
        char data[1024];
        while (true) {
            if (left() <= 0 || !wait(fd, false, left())) return "timeout";
            const auto count = recv(fd, data, sizeof data, 0);
            if (count == 0) return "";
            if (count < 0) return "no_connection";
            if (got.size() + static_cast<std::size_t>(count) > maximum) {
                got.append(data, maximum - got.size());
                return done(got) ? "" : "too_long";
            }
            got.append(data, static_cast<std::size_t>(count));
            if (done(got)) return "";
        }
    }

    std::string folder_;
    int connect_ms_;
    int total_ms_;
};

}  // namespace nexuswave
