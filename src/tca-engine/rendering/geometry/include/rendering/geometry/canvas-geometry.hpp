// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#pragma once

// C++ STL
#include <vector>

// Engine
#include "rendering/geometry/draw-command.hpp"
#include "rendering/geometry/primitives.hpp"

namespace tca::engine::rendering::internal {

/**
 * @brief Everything a canvas draws in one frame, as triangles: what a rendering backend receives.
 *
 * The commands are drawn in order, so later ones cover earlier ones. Each draws its own run of
 * indices, and each index names a vertex.
 */
struct canvas_geometry final {
    std::vector<primitives::canvas_vertex> vertices{};
    std::vector<primitives::vertex_index> indices{};
    std::vector<draw_command> commands{};

    /**
     * @brief Empties the geometry but keeps its allocated memory, ready for the next frame.
     */
    void clear() noexcept {
        vertices.clear();
        indices.clear();
        commands.clear();
    }
};

} // namespace tca::engine::rendering::internal
