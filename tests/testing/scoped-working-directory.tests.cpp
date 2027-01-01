// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#include "testing/scoped-working-directory.hpp"
#include "testing/scoped-temp-directory.hpp"

// C++ STL
#include <filesystem>
#include <stdexcept>

// Third-party
#include <catch2/catch_test_macros.hpp>

// Folders are compared with equivalent(), as the system may report the working directory with its
// symbolic links resolved (the temporary folder is behind one on macOS).
TEST_CASE("scoped_working_directory class tests",
          "[tca][engine][testing][scoped_working_directory]") {
    using namespace tca::engine::testing;

    const scoped_temp_directory tempDirectory{"tca-engine-scoped-working-directory-tests"};
    const auto previousPath{std::filesystem::current_path()};

    SECTION("The working directory is the given one while the object is alive") {
        const scoped_working_directory workingDirectory{tempDirectory.path()};

        CHECK(std::filesystem::equivalent(std::filesystem::current_path(), tempDirectory.path()));
    }

    SECTION("The previous working directory is restored once the object goes out of scope") {
        { const scoped_working_directory workingDirectory{tempDirectory.path()}; }

        CHECK(std::filesystem::current_path() == previousPath);
    }

    SECTION("The previous working directory is restored when an exception unwinds the scope") {
        const auto throwFromInside{[&tempDirectory] {
            const scoped_working_directory workingDirectory{tempDirectory.path()};

            throw std::runtime_error{"interrupted"};
        }};

        CHECK_THROWS_AS(throwFromInside(), std::runtime_error);
        CHECK(std::filesystem::current_path() == previousPath);
    }

    SECTION("Nested objects each restore the directory they found") {
        const auto nestedPath{tempDirectory.path() / "nested"};
        std::filesystem::create_directories(nestedPath);

        {
            const scoped_working_directory outer{tempDirectory.path()};

            {
                const scoped_working_directory inner{nestedPath};

                CHECK(std::filesystem::equivalent(std::filesystem::current_path(), nestedPath));
            }

            CHECK(
                std::filesystem::equivalent(std::filesystem::current_path(), tempDirectory.path()));
        }

        CHECK(std::filesystem::current_path() == previousPath);
    }

    SECTION("A folder that does not exist throws and leaves the working directory as it was") {
        CHECK_THROWS_AS(scoped_working_directory{tempDirectory.path() / "missing"},
                        std::filesystem::filesystem_error);
        CHECK(std::filesystem::current_path() == previousPath);
    }
}
