// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#pragma once

// C++ STL
#include <filesystem>
#include <functional>
#include <ostream>

namespace tca::engine::platform {

/**
 * @brief Puts the contents of a file on the stream it is given, reporting whether it could.
 *
 * A writer that returns false leaves the file it was writing untouched: the half-written
 * temporary is removed and the previous contents stay where they were.
 */
using file_contents_writer = std::function<bool(std::ostream&)>;

/**
 * @brief Options for the atomic file write. Default values guarantee the maximum data preservation
 * in case of serialization interruptions.
 */
struct atomic_write_options final {
    enum class write_mode {
        text,   // Text mode, can normalize line endings based on the platform
        binary, // write data as is, without touching bytes (e.g., does not change from \n to crlf
                // on Windows)
    };

    /**
     * @brief How to serialize data. Defaulted to binary.
     */
    write_mode mode{write_mode::binary};

    /**
     * @brief Path (folder + filename) of the temporary file. Leave empty to use the default
     *  convention (decided by the function).
     */
    std::filesystem::path temporary_file_path{};

    /**
     * @brief Whether to flush data before renaming the file. Defaulted to true.
     */
    bool flush_before_rename{true};

    /**
     * @brief Sugar. Default options.
     *
     * @return An instance with the default options.
     */
    constexpr static atomic_write_options default_options() noexcept {
        return atomic_write_options{};
    }
};

// Internal: exposed only so that the tests can replace the flush.
namespace details {
using file_flusher = std::function<bool(const std::filesystem::path&)>;

bool write_file_atomically(const std::filesystem::path& targetPath,
                           const file_contents_writer& writeContents,
                           const atomic_write_options& options,
                           const file_flusher& flushToDisk) noexcept;

/**
 * @brief Waits until the operating system has moved the contents of a file from its write-back
 * cache to the disk. The contents themselves are not changed.
 *
 * Called on the temporary before it is renamed over the target. Without it the rename may reach
 * the disk before the contents do, and a power loss in between would leave an empty or damaged
 * file where the previous one was.
 *
 * @param filePath The file to flush. It must exist already, and is not created if it does not.
 * @return True if the contents are on the disk. On false they may not be, so the file must not
 *  replace a good one.
 */
[[nodiscard]] bool flush_file_to_disk(const std::filesystem::path& filePath) noexcept;
} // namespace details

/**
 * @brief Writes a file so that an interrupted write cannot destroy what was there before.
 *
 * The contents go to a temporary file next to the target, which is then renamed over it. A
 * rename within one directory is atomic on every platform the engine targets, so a crash, a
 * power loss or a full disk part-way through leaves either the previous file or the new one —
 * never a truncated mixture of the two. This is what makes it worth using for anything a user
 * would be annoyed to lose: settings, save games, launcher configuration.
 *
 * The folders leading to the target are created if they are not there yet.
 *
 * @note Surviving a power loss relies on atomic_write_options::flush_before_rename, which is on by
 *  default and makes this wait for the disk. Without it the rename may reach the disk before the
 *  contents do, leaving a damaged file. The rename itself is not flushed: a power loss immediately
 *  after this returns may still bring the previous contents back, whole.
 *
 * @param targetPath The file to write.
 * @param writeContents Called with the stream to write the new contents to. Returning false
 *  aborts the write and leaves the target as it was.
 * @param options How to write the file. A temporary path that is not directly in the target's
 *  folder, or that is the target itself, is rejected before writeContents is called.
 * @return True if the new contents are the ones now stored at targetPath.
 */
bool write_file_atomically(
    const std::filesystem::path& targetPath, const file_contents_writer& writeContents,
    const atomic_write_options& options = atomic_write_options::default_options()) noexcept;

} // namespace tca::engine::platform
