// Copyright (c) 2027 Andrea Ballestrazzi
// SPDX-License-Identifier: MIT
#include "core/utilities/strong-typing.hpp"

// C++ STL
#include <compare>
#include <concepts>
#include <cstdint>
#include <memory>
#include <string>
#include <type_traits>

// Third-party
#include <catch2/catch_test_macros.hpp>

using namespace tca::engine::core;

namespace {

using first_id = strong_type<std::uint64_t, struct first_id_tag>;
using second_id = strong_type<std::uint64_t, struct second_id_tag>;

struct not_comparable final {
    int value{};
};

template <typename Type>
concept Addable = requires(Type a, Type b) { a + b; };

} // namespace

TEST_CASE("strong_type accepts only regular values that copy without throwing",
          "[tca][engine][core][utilities][strong_type]") {
    STATIC_REQUIRE(StrongTypeValue<int>);
    STATIC_REQUIRE(StrongTypeValue<std::uint64_t>);
    STATIC_REQUIRE(StrongTypeValue<double>);

    // Regular, but copying it may allocate and throw.
    STATIC_REQUIRE(std::regular<std::string>);
    STATIC_REQUIRE_FALSE(StrongTypeValue<std::string>);

    STATIC_REQUIRE_FALSE(StrongTypeValue<std::unique_ptr<int>>);
    STATIC_REQUIRE_FALSE(StrongTypeValue<not_comparable>);
}

TEST_CASE("strong_type keeps types with different tags apart",
          "[tca][engine][core][utilities][strong_type]") {
    STATIC_REQUIRE_FALSE(std::same_as<first_id, second_id>);
    STATIC_REQUIRE_FALSE(std::constructible_from<first_id, second_id>);
    STATIC_REQUIRE_FALSE(std::is_assignable_v<first_id&, second_id>);
    STATIC_REQUIRE_FALSE(std::equality_comparable_with<first_id, second_id>);
}

TEST_CASE("strong_type converts from and to its value only explicitly",
          "[tca][engine][core][utilities][strong_type]") {
    STATIC_REQUIRE(std::constructible_from<first_id, std::uint64_t>);
    STATIC_REQUIRE_FALSE(std::convertible_to<std::uint64_t, first_id>);
    STATIC_REQUIRE_FALSE(std::is_assignable_v<first_id&, std::uint64_t>);

    STATIC_REQUIRE_FALSE(std::constructible_from<std::uint64_t, first_id>);
    STATIC_REQUIRE(std::same_as<decltype(first_id{}.get()), std::uint64_t>);
}

TEST_CASE("strong_type holds and compares its value",
          "[tca][engine][core][utilities][strong_type]") {
    STATIC_REQUIRE(first_id{}.get() == 0);
    STATIC_REQUIRE(first_id{42}.get() == 42);

    STATIC_REQUIRE(first_id{42} == first_id{42});
    STATIC_REQUIRE(first_id{42} != first_id{7});
}

TEST_CASE("strong_type offers neither ordering nor arithmetic",
          "[tca][engine][core][utilities][strong_type]") {
    STATIC_REQUIRE_FALSE(std::three_way_comparable<first_id>);
    STATIC_REQUIRE_FALSE(std::totally_ordered<first_id>);
    STATIC_REQUIRE_FALSE(Addable<first_id>);
}

TEST_CASE("strong_type costs nothing over its value",
          "[tca][engine][core][utilities][strong_type]") {
    STATIC_REQUIRE(sizeof(first_id) == sizeof(std::uint64_t));
    STATIC_REQUIRE(alignof(first_id) == alignof(std::uint64_t));
    STATIC_REQUIRE(std::is_trivially_copyable_v<first_id>);
    STATIC_REQUIRE(std::regular<first_id>);
    STATIC_REQUIRE(std::is_nothrow_default_constructible_v<first_id>);
    STATIC_REQUIRE(std::is_nothrow_constructible_v<first_id, std::uint64_t>);
}
