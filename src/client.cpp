//
// Created by miria on 12/13/2026.
//
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstdio>
#include <iostream>
#include <string>
#include <thread>
#include "socket.hpp"

// Runs in the background: prints every broadcast the server sends on `port`.
void listen_broadcasts(int port)
{
    Socket sock(socket(AF_INET, SOCK_DGRAM, 0));
    if (sock.fd() < 0)
    {
        perror("broadcast socket");
        return;
    }

    // lets several clients on the same machine listen on the same port
    int yes = 1;
    if (setsockopt(sock.fd(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0)
    {
        perror("SO_REUSEADDR");
        return;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sock.fd(), (sockaddr*)&addr, sizeof(addr)) < 0)
    {
        perror("broadcast bind");
        return;
    }

    while (true)
    {
        char buf[512];
        ssize_t r = recvfrom(sock.fd(), buf, sizeof(buf), 0, nullptr, nullptr);
        if (r > 0)
            std::cout << "[BROADCAST] " << std::string(buf, r) << std::flush;
    }
}

int main(int argc, char* argv[])
{
    // usage: ./client <ip> <port> <TCP|UDP>
    if (argc < 4)
    {
        std::cerr << "Usage: " << argv[0] << " <ip> <port> <TCP|UDP>\n";
        return -1;
    }

    int port = std::stoi(argv[2]);
    std::string mode = argv[3];
    if (mode != "TCP" && mode != "UDP")
    {
        std::cerr << "Mode must be TCP or UDP\n";
        return -1;
    }
    bool use_tcp = (mode == "TCP");

    // the server broadcasts on port + 1; listen for it in the background
    std::thread listener(listen_broadcasts, port + 1);
    listener.detach();

    Socket sock(socket(AF_INET, use_tcp ? SOCK_STREAM : SOCK_DGRAM, 0));
    if (sock.fd() < 0)
    {
        perror("socket");
        return -2;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    if (inet_pton(AF_INET, argv[1], &server.sin_addr) != 1)
    {
        std::cerr << "Invalid IP address: " << argv[1] << "\n";
        return -3;
    }

    if (use_tcp)
    {
        if (connect(sock.fd(), (sockaddr*)&server, sizeof(server)) < 0)
        {
            perror("connect");
            return -4;
        }
    }
    else
    {
        // UDP can lose packets: don't wait more than 3 seconds for a reply
        timeval tv{3, 0};
        if (setsockopt(sock.fd(), SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
        {
            perror("SO_RCVTIMEO");
            return -5;
        }
    }

    std::cout << "Connected over " << mode << ". Type commands (QUIT to exit):\n";

    std::string line;
    while (std::getline(std::cin, line))
    {
        if (line == "QUIT") break;
        if (line.empty()) continue;

        char buf[1500];
        ssize_t r;

        if (use_tcp)
        {
            line += '\n';   // the server knows where the command ends
            if (send(sock.fd(), line.data(), line.size(), 0) < 0)
            {
                perror("send");
                break;
            }
            r = recv(sock.fd(), buf, sizeof(buf), 0);
            if (r <= 0)
            {
                std::cout << "Server closed the connection\n";
                break;
            }
        }
        else
        {
            if (sendto(sock.fd(), line.data(), line.size(), 0,
                       (sockaddr*)&server, sizeof(server)) < 0)
            {
                perror("sendto");
                continue;
            }
            r = recvfrom(sock.fd(), buf, sizeof(buf), 0, nullptr, nullptr);
            if (r <= 0)
            {
                std::cout << "No reply (timeout)\n";
                continue;
            }
        }

        std::cout << std::string(buf, r) << std::flush;
    }

    return 0;
}