module;

#include <unistd.h>
#include <utility>

export module ScopedFd;

export class ScopedFd {
public:
    explicit ScopedFd(int fd) noexcept
        : m_fd(fd) {
    }
    ~ScopedFd() {
        reset();
    }

    ScopedFd(const ScopedFd&) = delete;
    ScopedFd& operator=(const ScopedFd&) = delete;

    ScopedFd(ScopedFd&& other) noexcept
        : m_fd(std::exchange(other.m_fd, -1)) {
    }
    ScopedFd& operator=(ScopedFd&& other) noexcept {
        if (this != &other)
            reset(std::exchange(other.m_fd, -1));
        return *this;
    }

    [[nodiscard]] int get() const noexcept { return m_fd; }
    [[nodiscard]] bool isValid() const noexcept { return m_fd >= 0; }

    void reset(int fd = -1) noexcept {
        if (m_fd >= 0)
            close(m_fd);
        m_fd = fd;
    }

private:
    int m_fd = -1;
};
