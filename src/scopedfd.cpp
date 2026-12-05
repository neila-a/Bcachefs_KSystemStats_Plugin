module;

#include <unistd.h>

export module ScopedFd;

export struct ScopedFd {
    explicit ScopedFd(int descriptor) noexcept : fd(descriptor) {}
    ~ScopedFd() {
        if (fd >= 0)
            close(fd);
    }

    const int fd;
};
