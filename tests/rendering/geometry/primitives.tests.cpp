// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#include "rendering/geometry/primitives.hpp"

// C++ STL
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

// Third-party
#include <catch2/catch_test_macros.hpp>

// Engine
#include "rendering/types/colors.hpp"

TEST_CASE("canvas_vertex stores its colour as red, green, blue, alpha",
          "[tca][engine][rendering][geometry][canvas_vertex]") {
    using tca::engine::rendering::color;
    using tca::engine::rendering::internal::primitives::canvas_vertex;

    // Four different values, so that any two swapped components are noticed.
    canvas_vertex vertex{};
    vertex.vertex_color = color{1, 2, 3, 4};

    // The vertex as the GPU will see it: raw bytes, with no member names.
    const auto bytes{std::bit_cast<std::array<std::uint8_t, sizeof(canvas_vertex)>>(vertex)};
    constexpr std::size_t COLOR_OFFSET{offsetof(canvas_vertex, vertex_color)};

    CHECK(bytes[COLOR_OFFSET] == 1);
    CHECK(bytes[COLOR_OFFSET + 1] == 2);
    CHECK(bytes[COLOR_OFFSET + 2] == 3);
    CHECK(bytes[COLOR_OFFSET + 3] == 4);
}
