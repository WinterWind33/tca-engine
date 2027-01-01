// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#include "platform/atomic-file-write.hpp"

// Engine testing support
#include "testing/scoped-temp-directory.hpp"
#include "testing/scoped-working-directory.hpp"

// Third-party
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

// C++ STL
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace tca::engine::platform;

namespace {

void write_file(const std::filesystem::path& filePath, const std::string_view contents) {
    std::ofstream outputStream{filePath};
    outputStream << contents;
}

[[nodiscard]] std::string file_contents(const std::filesystem::path& filePath) {
    std::ifstream inputStream{filePath};

    return std::string{std::istreambuf_iterator<char>{inputStream},
                       std::istreambuf_iterator<char>{}};
}

// The temporary the write goes through must not be left behind: a settings folder filling up
// with them would be a bug of its own.
[[nodiscard]] bool holds_only(const std::filesystem::path& directoryPath,
                              const std::filesystem::path& expectedFilePath) {
    for (const auto& entry : std::filesystem::directory_iterator{directoryPath}) {
        if (entry.path() != expectedFilePath) {
            return false;
        }
    }

    return true;
}

// The two below skip the newline translation the helpers above go through, so what a test compares
// is what is really on the disk.
void write_bytes(const std::filesystem::path& filePath, const std::string_view bytes) {
    std::ofstream outputStream{filePath, std::ios::binary};
    outputStream << bytes;
}

[[nodiscard]] std::string file_bytes(const std::filesystem::path& filePath) {
    std::ifstream inputStream{filePath, std::ios::binary};

    return std::string{std::istreambuf_iterator<char>{inputStream},
                       std::istreambuf_iterator<char>{}};
}

[[nodiscard]] file_contents_writer writer_of(const std::string_view contents) {
    return [contents = std::string{contents}](std::ostream& outputStream) {
        outputStream << contents;

        return true;
    };
}

// What a stream opened in text mode makes of "one\ntwo\n" on the platform running the test.
#ifdef _WIN32
constexpr std::string_view TWO_LINES_IN_TEXT_MODE{"one\r\ntwo\r\n"};
#else
constexpr std::string_view TWO_LINES_IN_TEXT_MODE{"one\ntwo\n"};
#endif

} // namespace

TEST_CASE("write_file_atomically tests", "[tca][engine][platform][atomic_file_write]") {
    const tca::engine::testing::scoped_temp_directory tempDirectory{"tca-engine-atomic-file-write"};
    const auto filePath{tempDirectory.path() / "user.data"};

    SECTION("A file that is not there yet is created with what the writer put on the stream") {
        REQUIRE(write_file_atomically(filePath, [](std::ostream& outputStream) {
            outputStream << "first contents";

            return true;
        }));

        REQUIRE(file_contents(filePath) == "first contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("The folders leading to the file are created") {
        const auto nestedFilePath{tempDirectory.path() / "profiles" / "player-1" / "user.data"};

        REQUIRE(write_file_atomically(nestedFilePath, [](std::ostream& outputStream) {
            outputStream << "nested";

            return true;
        }));

        REQUIRE(file_contents(nestedFilePath) == "nested");
    }

    SECTION("A second write replaces the contents of the first") {
        REQUIRE(write_file_atomically(filePath, [](std::ostream& outputStream) {
            outputStream << "a much longer first version";

            return true;
        }));

        REQUIRE(write_file_atomically(filePath, [](std::ostream& outputStream) {
            outputStream << "second";

            return true;
        }));

        REQUIRE(file_contents(filePath) == "second");
    }

    SECTION("A writer that gives up part-way through leaves the previous contents intact") {
        write_file(filePath, "the previously saved contents");

        REQUIRE_FALSE(write_file_atomically(filePath, [](std::ostream& outputStream) {
            outputStream << "half of the new c";

            return false;
        }));

        REQUIRE(file_contents(filePath) == "the previously saved contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("A writer that throws part-way through leaves the previous contents intact") {
        write_file(filePath, "the previously saved contents");

        REQUIRE_FALSE(write_file_atomically(filePath, [](std::ostream& outputStream) -> bool {
            outputStream << "half of the new c";

            throw std::runtime_error{"interrupted"};
        }));

        REQUIRE(file_contents(filePath) == "the previously saved contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("A failed write does not create the file it was going to replace") {
        REQUIRE_FALSE(write_file_atomically(filePath, [](std::ostream& /*outputStream*/) {
            return false;
        }));

        REQUIRE_FALSE(std::filesystem::exists(filePath));
    }

    SECTION("Writing over something that is not a file reports failure instead of throwing") {
        const auto directoryPath{tempDirectory.path() / "not-a-file"};
        std::filesystem::create_directories(directoryPath);

        REQUIRE_FALSE(write_file_atomically(directoryPath, [](std::ostream& outputStream) {
            outputStream << "contents";

            return true;
        }));

        REQUIRE(std::filesystem::is_directory(directoryPath));
    }

    SECTION("An empty path and an empty writer are refused rather than acted on") {
        REQUIRE_FALSE(write_file_atomically({}, [](std::ostream& /*outputStream*/) {
            return true;
        }));

        REQUIRE_FALSE(write_file_atomically(filePath, file_contents_writer{}));
        REQUIRE_FALSE(std::filesystem::exists(filePath));
    }
}

TEST_CASE("write_file_atomically without options tests",
          "[tca][engine][platform][atomic_file_write]") {
    const tca::engine::testing::scoped_temp_directory tempDirectory{"tca-engine-atomic-file-write"};
    const auto filePath{tempDirectory.path() / "user.data"};

    SECTION("The contents are written in binary mode, as the default options ask for") {
        REQUIRE(write_file_atomically(filePath, writer_of("one\ntwo\n")));

        REQUIRE(file_bytes(filePath) == "one\ntwo\n");
    }

    SECTION("The temporary is the target's name followed by .tmp") {
        bool defaultTemporaryExisted{false};

        REQUIRE(write_file_atomically(filePath, [&](std::ostream& /*outputStream*/) {
            defaultTemporaryExisted =
                std::filesystem::exists(tempDirectory.path() / "user.data.tmp");

            return true;
        }));

        REQUIRE(defaultTemporaryExisted);
    }
}

TEST_CASE("atomic_write_options tests", "[tca][engine][platform][atomic_file_write]") {
    SECTION("The defaults are the ones that preserve the most data") {
        const atomic_write_options options{};

        REQUIRE(options.mode == atomic_write_options::write_mode::binary);
        REQUIRE(options.temporary_file_path.empty());
        REQUIRE(options.flush_before_rename);
    }

    SECTION("default_options() is a default-constructed instance") {
        const atomic_write_options expectedOptions{};
        const auto options{atomic_write_options::default_options()};

        REQUIRE(options.mode == expectedOptions.mode);
        REQUIRE(options.temporary_file_path == expectedOptions.temporary_file_path);
        REQUIRE(options.flush_before_rename == expectedOptions.flush_before_rename);
    }
}

TEST_CASE("write_file_atomically write mode tests", "[tca][engine][platform][atomic_file_write]") {
    const tca::engine::testing::scoped_temp_directory tempDirectory{"tca-engine-atomic-file-write"};
    const auto filePath{tempDirectory.path() / "user.data"};

    atomic_write_options options{};

    SECTION("Binary mode leaves the line endings as the writer put them") {
        options.mode = atomic_write_options::write_mode::binary;

        REQUIRE(write_file_atomically(filePath, writer_of("lf\ncrlf\r\ncr\r"), options));

        REQUIRE(file_bytes(filePath) == "lf\ncrlf\r\ncr\r");
    }

    SECTION("Binary mode writes every byte value as it is") {
        options.mode = atomic_write_options::write_mode::binary;

        std::string everyByte{};
        for (int value{0}; value < 256; ++value) {
            everyByte.push_back(static_cast<char>(value));
        }

        REQUIRE(write_file_atomically(filePath, writer_of(everyByte), options));

        // Compared outside of REQUIRE, which would print the unprintable on failure.
        const bool bytesAreTheSame{file_bytes(filePath) == everyByte};
        REQUIRE(bytesAreTheSame);
    }

    SECTION("Text mode writes the line endings of the platform") {
        options.mode = atomic_write_options::write_mode::text;

        REQUIRE(write_file_atomically(filePath, writer_of("one\ntwo\n"), options));

        REQUIRE(file_bytes(filePath) == TWO_LINES_IN_TEXT_MODE);
    }
}

TEST_CASE("write_file_atomically temporary path tests",
          "[tca][engine][platform][atomic_file_write]") {
    const tca::engine::testing::scoped_temp_directory tempDirectory{"tca-engine-atomic-file-write"};
    const auto targetFolder{tempDirectory.path() / "saves"};
    const auto filePath{targetFolder / "user.data"};
    const auto customTemporaryPath{targetFolder / "in-progress.part"};

    std::filesystem::create_directories(targetFolder);

    atomic_write_options options{};

    SECTION("An empty temporary path falls back to the target's name followed by .tmp") {
        bool defaultTemporaryExisted{false};

        REQUIRE(write_file_atomically(
            filePath,
            [&](std::ostream& /*outputStream*/) {
                defaultTemporaryExisted = std::filesystem::exists(targetFolder / "user.data.tmp");

                return true;
            },
            options));

        REQUIRE(defaultTemporaryExisted);
        REQUIRE(holds_only(targetFolder, filePath));
    }

    SECTION("A custom temporary path is the one written through, in place of the default one") {
        options.temporary_file_path = customTemporaryPath;

        bool customTemporaryExisted{false};
        bool defaultTemporaryExisted{false};

        REQUIRE(write_file_atomically(
            filePath,
            [&](std::ostream& outputStream) {
                customTemporaryExisted = std::filesystem::exists(customTemporaryPath);
                defaultTemporaryExisted = std::filesystem::exists(targetFolder / "user.data.tmp");
                outputStream << "contents";

                return true;
            },
            options));

        REQUIRE(customTemporaryExisted);
        REQUIRE_FALSE(defaultTemporaryExisted);
        REQUIRE(file_bytes(filePath) == "contents");
        REQUIRE(holds_only(targetFolder, filePath));
    }

    SECTION("The folders leading to the target are created with a custom temporary path too") {
        const auto nestedFolder{targetFolder / "profiles" / "player-1"};
        const auto nestedFilePath{nestedFolder / "user.data"};
        options.temporary_file_path = nestedFolder / "in-progress.part";

        REQUIRE(write_file_atomically(nestedFilePath, writer_of("nested"), options));

        REQUIRE(file_bytes(nestedFilePath) == "nested");
        REQUIRE(holds_only(nestedFolder, nestedFilePath));
    }

    SECTION("What an earlier crash left at the temporary path does not end up in the target") {
        write_bytes(customTemporaryPath, "a long leftover of a write that never finished");
        options.temporary_file_path = customTemporaryPath;

        REQUIRE(write_file_atomically(filePath, writer_of("new"), options));

        REQUIRE(file_bytes(filePath) == "new");
        REQUIRE(holds_only(targetFolder, filePath));
    }

    SECTION("The target's folder spelled differently is still the target's folder") {
        options.temporary_file_path = targetFolder / "." / "in-progress.part";

        REQUIRE(write_file_atomically(filePath, writer_of("contents"), options));

        REQUIRE(file_bytes(filePath) == "contents");
        REQUIRE(holds_only(targetFolder, filePath));
    }

    SECTION("A relative temporary path is accepted next to a relative target") {
        const tca::engine::testing::scoped_working_directory workingDirectory{targetFolder};
        options.temporary_file_path = "in-progress.part";

        REQUIRE(write_file_atomically("user.data", writer_of("contents"), options));

        REQUIRE(file_bytes(filePath) == "contents");
        REQUIRE(holds_only(targetFolder, filePath));
    }

    SECTION("A temporary path outside the target's folder is rejected") {
        const auto siblingFolder{tempDirectory.path() / "elsewhere"};
        const auto subfolder{targetFolder / "nested"};
        std::filesystem::create_directories(siblingFolder);
        std::filesystem::create_directories(subfolder);
        write_bytes(filePath, "the previously saved contents");

        SECTION("In a sibling folder") {
            options.temporary_file_path = siblingFolder / "in-progress.part";
        }

        SECTION("In the parent folder") {
            options.temporary_file_path = tempDirectory.path() / "in-progress.part";
        }

        SECTION("In a subfolder, which may be on another volume") {
            options.temporary_file_path = subfolder / "in-progress.part";
        }

        SECTION("Starting with the target's folder but climbing out of it") {
            options.temporary_file_path = targetFolder / ".." / "in-progress.part";
        }

        bool writerWasCalled{false};

        REQUIRE_FALSE(write_file_atomically(
            filePath,
            [&](std::ostream& outputStream) {
                writerWasCalled = true;
                outputStream << "new contents";

                return true;
            },
            options));

        REQUIRE_FALSE(writerWasCalled);
        REQUIRE_FALSE(std::filesystem::exists(options.temporary_file_path));
        REQUIRE(file_bytes(filePath) == "the previously saved contents");
    }

    SECTION("The target itself is rejected as the temporary, as opening it would truncate it") {
        write_bytes(filePath, "the previously saved contents");

        SECTION("Spelled the same") {
            options.temporary_file_path = filePath;
        }

        SECTION("Spelled differently") {
            options.temporary_file_path = targetFolder / "." / "user.data";
        }

        REQUIRE_FALSE(write_file_atomically(filePath, writer_of("new contents"), options));

        REQUIRE(file_bytes(filePath) == "the previously saved contents");
    }

    SECTION("A temporary path that cannot be opened reports failure and is left alone") {
        write_bytes(filePath, "the previously saved contents");
        std::filesystem::create_directories(customTemporaryPath);
        options.temporary_file_path = customTemporaryPath;

        REQUIRE_FALSE(write_file_atomically(filePath, writer_of("new contents"), options));

        REQUIRE(file_bytes(filePath) == "the previously saved contents");
        REQUIRE(std::filesystem::is_directory(customTemporaryPath));
    }
}

// Whether the bytes really reached the disk before the rename cannot be observed from here. What
// can be is that asking for it changes neither the outcome of a write nor the handling of a failed
// one, whichever options it is combined with.
TEST_CASE("write_file_atomically option combinations tests",
          "[tca][engine][platform][atomic_file_write]") {
    const tca::engine::testing::scoped_temp_directory tempDirectory{"tca-engine-atomic-file-write"};
    const auto filePath{tempDirectory.path() / "user.data"};

    const bool flushBeforeRename{GENERATE(false, true)};
    const bool useCustomTemporary{GENERATE(false, true)};
    const auto mode{
        GENERATE(atomic_write_options::write_mode::text, atomic_write_options::write_mode::binary)};

    CAPTURE(flushBeforeRename, useCustomTemporary,
            mode == atomic_write_options::write_mode::binary);

    atomic_write_options options{};
    options.mode = mode;
    options.flush_before_rename = flushBeforeRename;
    if (useCustomTemporary) {
        options.temporary_file_path = tempDirectory.path() / "in-progress.part";
    }

    write_bytes(filePath, "the previously saved contents");

    SECTION("A successful write replaces the previous contents") {
        REQUIRE(write_file_atomically(filePath, writer_of("new"), options));

        REQUIRE(file_bytes(filePath) == "new");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("A writer that puts nothing on the stream leaves an empty file") {
        REQUIRE(write_file_atomically(filePath, writer_of(""), options));

        REQUIRE(std::filesystem::exists(filePath));
        REQUIRE(file_bytes(filePath).empty());
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("A writer that gives up leaves the previous contents intact") {
        REQUIRE_FALSE(write_file_atomically(
            filePath,
            [](std::ostream& outputStream) {
                outputStream << "half of the new c";

                return false;
            },
            options));

        REQUIRE(file_bytes(filePath) == "the previously saved contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("A writer that throws leaves the previous contents intact") {
        REQUIRE_FALSE(write_file_atomically(
            filePath,
            [](std::ostream& outputStream) -> bool {
                outputStream << "half of the new c";

                throw std::runtime_error{"interrupted"};
            },
            options));

        REQUIRE(file_bytes(filePath) == "the previously saved contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("A stream that failed counts as a failed write, whatever the writer reports") {
        REQUIRE_FALSE(write_file_atomically(
            filePath,
            [](std::ostream& outputStream) {
                outputStream << "half of the new c";
                outputStream.setstate(std::ios::badbit);

                return true;
            },
            options));

        REQUIRE(file_bytes(filePath) == "the previously saved contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("An empty path and an empty writer are refused") {
        REQUIRE_FALSE(write_file_atomically({}, writer_of("contents"), options));
        REQUIRE_FALSE(write_file_atomically(filePath, file_contents_writer{}, options));

        REQUIRE(file_bytes(filePath) == "the previously saved contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }
}

// The flush is replaced by one that records what it was called with, as the real one leaves nothing
// behind that a test could look at.
TEST_CASE("write_file_atomically flush to disk tests",
          "[tca][engine][platform][atomic_file_write][flush]") {
    const tca::engine::testing::scoped_temp_directory tempDirectory{"tca-engine-atomic-file-write"};
    const auto filePath{tempDirectory.path() / "user.data"};

    write_bytes(filePath, "the previously saved contents");

    atomic_write_options options{};
    std::vector<std::filesystem::path> flushedPaths{};

    const details::file_flusher recordingFlusher{
        [&flushedPaths](const std::filesystem::path& flushedPath) {
            flushedPaths.push_back(flushedPath);

            return true;
        }};

    SECTION("The default temporary is flushed, once") {
        REQUIRE(
            details::write_file_atomically(filePath, writer_of("new"), options, recordingFlusher));

        REQUIRE(flushedPaths.size() == 1);
        REQUIRE(flushedPaths.front() == tempDirectory.path() / "user.data.tmp");
        REQUIRE(file_bytes(filePath) == "new");
    }

    SECTION("A custom temporary is flushed, once") {
        options.temporary_file_path = tempDirectory.path() / "in-progress.part";

        REQUIRE(
            details::write_file_atomically(filePath, writer_of("new"), options, recordingFlusher));

        REQUIRE(flushedPaths.size() == 1);
        REQUIRE(flushedPaths.front() == options.temporary_file_path);
        REQUIRE(file_bytes(filePath) == "new");
    }

    SECTION("The flush comes after the whole contents are written and before the rename") {
        std::string temporaryWhenFlushed{};
        std::string targetWhenFlushed{};

        REQUIRE(details::write_file_atomically(filePath, writer_of("new"), options,
                                               [&](const std::filesystem::path& temporaryPath) {
                                                   temporaryWhenFlushed = file_bytes(temporaryPath);
                                                   targetWhenFlushed = file_bytes(filePath);

                                                   return true;
                                               }));

        REQUIRE(temporaryWhenFlushed == "new");
        REQUIRE(targetWhenFlushed == "the previously saved contents");
        REQUIRE(file_bytes(filePath) == "new");
    }

    SECTION("Nothing is flushed when the options do not ask for it") {
        options.flush_before_rename = false;

        REQUIRE(
            details::write_file_atomically(filePath, writer_of("new"), options, recordingFlusher));

        REQUIRE(flushedPaths.empty());
        REQUIRE(file_bytes(filePath) == "new");
    }

    SECTION("Nothing is flushed when the writer gives up") {
        REQUIRE_FALSE(details::write_file_atomically(
            filePath,
            [](std::ostream& /*outputStream*/) {
                return false;
            },
            options, recordingFlusher));

        REQUIRE(flushedPaths.empty());
    }

    SECTION("Nothing is flushed when the writer throws") {
        REQUIRE_FALSE(details::write_file_atomically(
            filePath,
            [](std::ostream& /*outputStream*/) -> bool {
                throw std::runtime_error{"interrupted"};
            },
            options, recordingFlusher));

        REQUIRE(flushedPaths.empty());
    }

    SECTION("A flush that fails leaves the previous contents intact") {
        REQUIRE_FALSE(details::write_file_atomically(filePath, writer_of("new"), options,
                                                     [](const std::filesystem::path& /*path*/) {
                                                         return false;
                                                     }));

        REQUIRE(file_bytes(filePath) == "the previously saved contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }

    SECTION("A flush that throws leaves the previous contents intact") {
        REQUIRE_FALSE(details::write_file_atomically(
            filePath, writer_of("new"), options, [](const std::filesystem::path& /*path*/) -> bool {
                throw std::runtime_error{"interrupted"};
            }));

        REQUIRE(file_bytes(filePath) == "the previously saved contents");
        REQUIRE(holds_only(tempDirectory.path(), filePath));
    }
}

TEST_CASE("flush_file_to_disk tests", "[tca][engine][platform][atomic_file_write][flush]") {
    const tca::engine::testing::scoped_temp_directory tempDirectory{"tca-engine-atomic-file-write"};
    const auto filePath{tempDirectory.path() / "user.data"};

    SECTION("An existing file is flushed and keeps its contents") {
        write_bytes(filePath, "contents");

        REQUIRE(details::flush_file_to_disk(filePath));
        REQUIRE(file_bytes(filePath) == "contents");
    }

    // Windows refuses to open a file when the sharing asked for leaves out what others do with it.
    SECTION("A file something else holds open for writing is still flushed") {
        write_bytes(filePath, "contents");
        const std::ofstream otherStream{filePath, std::ios::binary | std::ios::app};
        REQUIRE(otherStream.is_open());

        REQUIRE(details::flush_file_to_disk(filePath));
        REQUIRE(file_bytes(filePath) == "contents");
    }

    SECTION("A file that is not there is reported as a failure and not created") {
        REQUIRE_FALSE(details::flush_file_to_disk(filePath));
        REQUIRE_FALSE(std::filesystem::exists(filePath));
    }
}
