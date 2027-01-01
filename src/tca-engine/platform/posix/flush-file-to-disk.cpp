// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#include "platform/atomic-file-write.hpp"

// C++ STL
#include <cerrno>
#include <filesystem>

// POSIX
#include <fcntl.h>
#include <unistd.h>

namespace tca::engine::platform::details {

namespace {

[[nodiscard]] bool flush_descriptor(const int fileDescriptor) noexcept {
#if defined(__APPLE__)
    // On macOS fsync() stops at the drive's own cache, which a power loss empties too. Not every
    // file system supports going further, so fsync() remains the fallback.
    int fullFlushResult{};
    do {
        fullFlushResult = ::fcntl(fileDescriptor, F_FULLFSYNC);
    } while (fullFlushResult == -1 && errno == EINTR);

    if (fullFlushResult == 0) {
        return true;
    }

    // The disk itself failed. An fsync() after that may still succeed, and would hide it.
    if (errno == EIO) {
        return false;
    }
#endif

    int result{};
    do {
        result = ::fsync(fileDescriptor);
    } while (result == -1 && errno == EINTR);

    return result == 0;
}

} // namespace

bool flush_file_to_disk(const std::filesystem::path& filePath) noexcept {
    const int fileDescriptor{::open(filePath.c_str(), O_WRONLY | O_CLOEXEC)};
    if (fileDescriptor == -1) {
        return false;
    }

    const bool wasFlushed{flush_descriptor(fileDescriptor)};
    ::close(fileDescriptor);

    return wasFlushed;
}

} // namespace tca::engine::platform::details
