// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#pragma once

// C++ STL
#include <filesystem>
#include <system_error>

namespace tca::engine::testing {

/**
 * @brief RAII helper changing the working directory for the lifetime of the object, restoring the
 * previous one afterwards so other tests keep finding the resources they load by relative path.
 *
 * @note The working directory belongs to the whole process, so this is not for tests running in
 * parallel threads. When moving into a scoped_temp_directory, declare this one after it: Windows
 * does not delete a folder that is still the working directory.
 */
class scoped_working_directory final {
public:
    /**
     * @brief Construct a new scoped working directory object, moving the process into the given
     * directory.
     *
     * @param newWorkingDirectory The directory to move into, which must exist already.
     * @throws std::filesystem::filesystem_error If the working directory cannot be changed.
     */
    explicit scoped_working_directory(const std::filesystem::path& newWorkingDirectory)
        : m_previous{std::filesystem::current_path()} {
        std::filesystem::current_path(newWorkingDirectory);
    }

    ~scoped_working_directory() {
        std::error_code ignoredError{};
        std::filesystem::current_path(m_previous, ignoredError);
    }

    scoped_working_directory(const scoped_working_directory&) = delete;
    scoped_working_directory& operator=(const scoped_working_directory&) = delete;

private:
    std::filesystem::path m_previous;
};

} // namespace tca::engine::testing
