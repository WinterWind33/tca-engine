// Copyright (c) 2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#include "rendering/geometry/canvas-geometry.hpp"

// C++ STL
#include <cstddef>

// Third-party
#include <catch2/catch_test_macros.hpp>

// Engine
#include "rendering/geometry/draw-command.hpp"
#include "rendering/geometry/primitives.hpp"
#include "rendering/types/colors.hpp"

using namespace tca::engine::rendering;
using namespace tca::engine::rendering::internal;

namespace {

// A rectangle from (10, 20) to (110, 70) showing a whole texture, drawn by a single command:
//
//   (10, 20)  0 ------- 1  (110, 20)
//             |  \      |
//             |     \   |
//   (10, 70)  2 ------- 3  (110, 70)
canvas_geometry make_rectangle() {
    canvas_geometry geometry{};

    geometry.vertices.push_back(primitives::canvas_vertex{10.f, 20.f, 0.f, 0.f, colors::BLACK});
    geometry.vertices.push_back(primitives::canvas_vertex{110.f, 20.f, 1.f, 0.f, colors::RED});
    geometry.vertices.push_back(primitives::canvas_vertex{10.f, 70.f, 0.f, 1.f, colors::GREEN});
    geometry.vertices.push_back(primitives::canvas_vertex{110.f, 70.f, 1.f, 1.f, colors::BLUE});

    // Two triangles sharing the diagonal from 0 to 3, both counter-clockwise on screen.
    geometry.indices.push_back(0);
    geometry.indices.push_back(3);
    geometry.indices.push_back(1);
    geometry.indices.push_back(0);
    geometry.indices.push_back(2);
    geometry.indices.push_back(3);

    geometry.commands.push_back(draw_command{
        .first_index = 0,
        .index_count = 6,
    });

    return geometry;
}

} // namespace

TEST_CASE("canvas_geometry keeps its memory when cleared",
          "[tca][engine][rendering][geometry][canvas_geometry]") {
    GIVEN("A rectangle built by hand") {
        canvas_geometry geometry{make_rectangle()};

        const std::size_t vertexCapacity{geometry.vertices.capacity()};
        const std::size_t indexCapacity{geometry.indices.capacity()};
        const std::size_t commandCapacity{geometry.commands.capacity()};

        // Otherwise comparing the capacities below would prove nothing.
        REQUIRE(vertexCapacity > 0);
        REQUIRE(indexCapacity > 0);
        REQUIRE(commandCapacity > 0);

        WHEN("It is cleared") {
            geometry.clear();

            THEN("Nothing is left to draw") {
                REQUIRE(geometry.vertices.empty());
                REQUIRE(geometry.indices.empty());
                REQUIRE(geometry.commands.empty());
            }

            THEN("Its memory is kept for the next frame") {
                REQUIRE(geometry.vertices.capacity() == vertexCapacity);
                REQUIRE(geometry.indices.capacity() == indexCapacity);
                REQUIRE(geometry.commands.capacity() == commandCapacity);
            }
        }
    }
}
