// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#pragma once

// C++ STL
#include <cstdint>

// Engine
#include "core/utilities/strong-typing.hpp"

namespace tca::engine::rendering {

/**
 * @brief Represents the ID of a texture sent to the GPU. Strong typed with std::uint64_t.
 */
using texture_id = core::strong_type<std::uint64_t, struct texture_id_tag>;

/**
 * @brief Invalid texture ID.
 */
constexpr texture_id INVALID_TEXTURE_ID{};

} // namespace tca::engine::rendering
