// Copyright (c) 2026-2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#pragma once

// C++ STL
#include <concepts>
#include <type_traits>

namespace tca::engine::core {

/**
 * @brief Concept defining what types can be used to create a strong type. For now, only regular
 *  types can be used. Constraints can be lowered later if needed.
 *
 * @tparam Type The type to check.
 */
template <typename Type>
concept StrongTypeValue = std::regular<Type> && std::is_nothrow_copy_constructible_v<Type>;

/**
 * @brief Utility class used to define a strong type starting from the given Type.
 *  Tag is only used to differentiate definitions, not actively used in the definition of the
 *  strong type.
 *
 * @tparam Type Type underneath the strong type.
 * @tparam Tag Tag used to differentiate strong types with the same underlying Type.
 */
template <StrongTypeValue Type, typename Tag>
class strong_type final {
public:
    using value_type = Type;

    constexpr strong_type() noexcept(std::is_nothrow_default_constructible_v<Type>) = default;
    constexpr explicit strong_type(const Type value) noexcept : m_value{value} {}

    [[nodiscard]] constexpr Type get() const noexcept {
        return m_value;
    }

    constexpr bool operator==(const strong_type&) const = default;

private:
    Type m_value{};
};

} // namespace tca::engine::core
