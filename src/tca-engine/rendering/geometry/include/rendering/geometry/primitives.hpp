// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#pragma once

// C++ STL
#include <cstddef> // for offsetof
#include <cstdint>
#include <type_traits>

// Engine
#include "rendering/types/colors.hpp"

namespace tca::engine::rendering::internal::primitives {

/**
 * @brief Vertex 2D primitive representation to send to the rendering backend.
 *
 * The colour is stored as 4 bytes: red, green, blue, alpha.
 */
struct canvas_vertex final {
    float x{};
    float y{};
    float u{};
    float v{};
    color vertex_color{};
};

static_assert(sizeof(canvas_vertex) == 20);
static_assert(offsetof(canvas_vertex, x) == 0);
static_assert(offsetof(canvas_vertex, y) == 4);
static_assert(offsetof(canvas_vertex, u) == 8);
static_assert(offsetof(canvas_vertex, v) == 12);
static_assert(offsetof(canvas_vertex, vertex_color) == 16);
static_assert(std::is_trivially_copyable_v<canvas_vertex>);

/**
 * @brief Position of a vertex in the geometry's vertex list. 32 bits wide because the backends
 *  copy indices to the GPU as they are.
 */
using vertex_index = std::uint32_t;

} // namespace tca::engine::rendering::internal::primitives
