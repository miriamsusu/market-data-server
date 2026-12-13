#pragma once

class Socket
{
private:

    int socket_fd;
    void set_fd(int fd);
public:
    explicit Socket(int fd);
    ~Socket();

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    Socket(Socket&& other) noexcept;             // moving is allowed
    Socket& operator=(Socket&& other) noexcept;

    int fd() const;

};