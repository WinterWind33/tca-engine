// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#include "platform/atomic-file-write.hpp"

// C++ STL
#include <filesystem>

// Windows
#include "platform/win32/windows.hpp"

// Third-party
#include <wil/resource.h>

namespace tca::engine::platform::details {

bool flush_file_to_disk(const std::filesystem::path& filePath) noexcept {
    // FlushFileBuffers needs write access, even though nothing is written here. Everything is
    // shared, so that an antivirus or a sync client holding the file open does not fail the flush.
    const wil::unique_hfile file{::CreateFileW(
        filePath.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file) {
        return false;
    }

    return ::FlushFileBuffers(file.get()) != FALSE;
}

} // namespace tca::engine::platform::details
