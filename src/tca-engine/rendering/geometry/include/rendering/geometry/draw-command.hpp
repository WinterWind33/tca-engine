// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#pragma once

// C++ STL
#include <cstdint>
#include <optional>

// Engine
#include "rendering/types/draw-modes.hpp"
#include "rendering/types/texture-id.hpp"

namespace tca::engine::rendering::internal {

/**
 * @brief A box on the screen outside which nothing is drawn: the GPU drops every pixel beyond its
 *  edges (the scissor test).
 *
 * In screen pixels, with the origin at the top-left corner and y pointing down. A box with no width
 * or height is empty: nothing is drawn at all.
 */
struct clip_rect final {
    /**
     * @brief X of the left edge.
     */
    float left{};

    /**
     * @brief Y of the top edge.
     */
    float top{};

    /**
     * @brief X of the right edge.
     */
    float right{};

    /**
     * @brief Y of the bottom edge, greater than top since y points down.
     */
    float bottom{};

    constexpr bool operator==(const clip_rect&) const noexcept = default;
};

/**
 * @brief Set of GPU settings that must be in place while draw commands are processed.
 */
struct draw_state final {
    /**
     * @brief The texture the vertices' UVs read from. Its colours are multiplied by the vertices'.
     */
    texture_id texture{INVALID_TEXTURE_ID};

    /**
     * @brief The box to draw inside of. No value means no clipping, unlike an empty box, which
     *  hides everything.
     */
    std::optional<clip_rect> clip{};

    /**
     * @brief How the drawn colours combine with what is already on screen: covering it or adding
     *  light to it.
     */
    blend_mode blend{blend_mode::normal};

    /**
     * @brief How the texture is read when drawn larger or smaller than its pixel size: blocky or
     *  smooth.
     */
    texture_filter filter{texture_filter::nearest};

    constexpr bool operator==(const draw_state&) const noexcept = default;
};

/**
 * @brief One draw call: a contiguous run of the geometry's indices, all drawn with the same state.
 */
struct draw_command final {
    /**
     * @brief Position in the geometry's index list of the first index to draw.
     */
    std::uint32_t first_index{};

    /**
     * @brief How many indices to draw, three per triangle.
     */
    std::uint32_t index_count{};

    /**
     * @brief The settings every triangle of this command is drawn with.
     */
    draw_state state{};
};

} // namespace tca::engine::rendering::internal
