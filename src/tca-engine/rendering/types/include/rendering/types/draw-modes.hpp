// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#pragma once

// C++ STL
#include <cstdint>

namespace tca::engine::rendering {

/**
 * @brief How a surface samples its sprites' textures when they are drawn larger or smaller than
 *  their pixel size.
 *
 * Only affects sampling: a sprite's geometry and UVs are the same whatever the filter. Shapes, the
 * background and the grid are always sampled linearly, since anti-aliased lines rely on it.
 */
enum class texture_filter : std::uint8_t {
    /**
     * @brief Each screen pixel takes the colour of the closest texel: crisp, blocky pixel art.
     *  The default.
     */
    nearest,

    /**
     * @brief Each screen pixel blends the closest texels: smooth, for non-pixel-art sprites.
     *
     * Blending reaches half a texel past a region's edge, so a sprite cut from an atlas picks up
     * the neighbouring region's texels along its border. Leave a gap between regions, or extrude
     * each region's edge texels into it, when drawing an atlas with this filter.
     */
    linear,
};

/**
 * @brief How what a scene draws combines with what is already on screen.
 */
enum class blend_mode : std::uint8_t {
    /**
     * @brief Alpha blending: the colour covers what is underneath by its alpha. The default.
     */
    normal,

    /**
     * @brief Additive blending: the colour, weighted by its alpha, is added to what is underneath,
     *  so it only ever brightens it and overlapping draws accumulate. For fire, light and glows.
     */
    additive,
};

} // namespace tca::engine::rendering
