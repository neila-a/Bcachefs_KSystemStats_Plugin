#include "scoped_fd.h"

#include <unistd.h>

#include <utility>

ScopedFd::ScopedFd(int fd) noexcept
    : m_fd(fd) {
}

ScopedFd::~ScopedFd() {
    reset();
}

ScopedFd::ScopedFd(ScopedFd&& other) noexcept
    : m_fd(std::exchange(other.m_fd, -1)) {
}

ScopedFd& ScopedFd::operator=(ScopedFd&& other) noexcept {
    if (this != &other)
        reset(std::exchange(other.m_fd, -1));
    return *this;
}

void ScopedFd::reset(int fd) noexcept {
    if (m_fd >= 0)
        close(m_fd);
    m_fd = fd;
}
