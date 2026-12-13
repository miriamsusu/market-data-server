#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include "socket.hpp"
#include "ticker_store.hpp"
#include "command_handler.hpp"
void broadcast_thread(int port, TickerStore& store, std::mutex& store_mutex)
{
    Socket sock(socket(AF_INET, SOCK_DGRAM,0));
    if (sock.fd()<0)
    {
        perror("UDP socket");
        return;
    }
    int yes=1;
    if (setsockopt(sock.fd(), SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes)) < 0)
    {
        perror("SO_BROADCAST");
        return;
    }

    sockaddr_in dest{};
    dest.sin_family=AF_INET;
    dest.sin_port=htons(port);
    dest.sin_addr.s_addr=INADDR_BROADCAST;

    while (1)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        std::vector<std::string> msgs;
        store_mutex.lock();
        for (const Ticker& t : store.get_all())
        {
            msgs.push_back("TICK " + t.get_name() + " " + std::to_string(t.get_last()) + "\n");

        }
        store_mutex.unlock();
        for (const std::string& m : msgs)
            sendto(sock.fd(), m.data(), m.size(), 0, (sockaddr*)&dest, sizeof(dest));
    }

}
void udp_thread(int port, TickerStore& store, std::mutex& store_mutex)
{
    Socket sock(socket(AF_INET, SOCK_DGRAM, 0));
    if (sock.fd() < 0)
    {
        perror("UDP socket");
        return;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sock.fd(), (struct sockaddr*)&addr, sizeof(addr)) < 0)
    {
        perror("UDP bind");
        return;
    }

    while (true)
    {
        char buf[512];
        sockaddr_in client{};
        socklen_t len = sizeof(client);
        ssize_t r = recvfrom(sock.fd(), buf, sizeof(buf), 0, (sockaddr*)&client, &len);
        if (r <= 0) continue;

        store_mutex.lock();
        std::string reply = handle_command(store, std::string(buf, r));
        store_mutex.unlock();

        sendto(sock.fd(), reply.data(), reply.size(), 0, (sockaddr*)&client, len);
    }
}

int main(int argc, char* argv[])
{
    // usage: ./server <port>
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <port>\n";
        return -1;
    }
    int port = std::stoi(argv[1]);

    Socket listener(socket(AF_INET, SOCK_STREAM, 0));
    if (listener.fd() < 0)
    {
        perror("socket");
        return -1;
    }

    int yes = 1;
    if (setsockopt(listener.fd(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0)
    {
        perror("setsockopt");
        return -2;
    }

    sockaddr_in server{};   // {} zeroes the struct, replacing memset
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    server.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(listener.fd(), (const struct sockaddr*)&server, sizeof(server)) < 0)
    {
        perror("bind");
        return -3;
    }
    if (listen(listener.fd(), 5) < 0)
    {
        perror("listen");
        return -4;
    }
    std::cout << "Listening on port " << port << " (TCP and UDP)\n";

    TickerStore store;
    std::mutex store_mutex;
    std::unordered_map<int, Socket> clients;
    std::unordered_map<int, std::string> buffers;   // unfinished command text per TCP client

    std::thread udp([&] { udp_thread(port, store, store_mutex); });
    std::thread bcast([&] { broadcast_thread(port + 1, store, store_mutex); });
    while (true)
    {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(listener.fd(), &read_fds);
        int max_fd = listener.fd();
        for (auto& [fd, sock] : clients)
        {
            FD_SET(fd, &read_fds);
            max_fd = std::max(max_fd, fd);
        }

        if (select(max_fd + 1, &read_fds, nullptr, nullptr, nullptr) < 0)
        {
            perror("select");
            continue;
        }

        if (FD_ISSET(listener.fd(), &read_fds))
        {
            int c = accept(listener.fd(), nullptr, nullptr);
            if (c >= 0) clients.emplace(c, Socket(c));
            else perror("accept");
        }

        std::vector<int> to_remove;
        for (auto& [fd, sock] : clients)
        {
            if (!FD_ISSET(fd, &read_fds)) continue;

            char buf[512];
            ssize_t recv_bytes = recv(fd, buf, sizeof(buf), 0);
            if (recv_bytes <= 0)
            {
                to_remove.push_back(fd);
                continue;
            }

            // TCP is a byte stream: collect bytes and handle one command per complete line
            std::string& pending = buffers[fd];
            pending.append(buf, recv_bytes);

            std::size_t newline;
            while ((newline = pending.find('\n')) != std::string::npos)
            {
                std::string line = pending.substr(0, newline);
                pending.erase(0, newline + 1);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.empty()) continue;

                store_mutex.lock();
                std::string reply = handle_command(store, line);
                store_mutex.unlock();

                send(fd, reply.data(), reply.size(), 0);
            }

            // a client that never sends a newline cannot grow the buffer forever
            if (pending.size() > 4096) to_remove.push_back(fd);
        }

        for (int fd : to_remove)
        {
            clients.erase(fd);
            buffers.erase(fd);
        }
    }
    bcast.join();
    udp.join();
    return 0;
}