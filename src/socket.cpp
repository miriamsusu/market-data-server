#include "socket.hpp"
#include <unistd.h>
#include <utility>

Socket::Socket(int fd) : socket_fd(fd) {}

Socket::~Socket()
{
    if (socket_fd>=0)
        close(socket_fd);

}
Socket::Socket(Socket&& other) noexcept
    : socket_fd(other.fd())
{
    other.set_fd(-1);
}

Socket& Socket::operator=(Socket&& other) noexcept {
    if (this==&other)
    {
        return *this;
    }
    if (this->socket_fd>=0)
    {
        close(this->socket_fd);
    }
    this->set_fd(other.fd());
    other.set_fd(-1);
    return *this;
}

int Socket::fd() const {
    return this->socket_fd;
}

void Socket::set_fd(int fd)
{
    this->socket_fd=fd;
}
