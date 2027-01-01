# Copyright (c) 2026-2027 Andrea Ballestrazzi
# SPDX-License-Identifier: MIT

set(_TCAERT_INCLUDE_DIR include/rendering/types)

set(TCA_ENGINE_RENDERING_TYPES_HEADER_FILES

  # TODO: Remove these once milesone is done.
  include/rendering/colors.hpp
  include/rendering/color-conversions.hpp
  ${_TCAERT_INCLUDE_DIR}/colors.hpp
  ${_TCAERT_INCLUDE_DIR}/color-conversions.hpp
  ${_TCAERT_INCLUDE_DIR}/texture-id.hpp
  ${_TCAERT_INCLUDE_DIR}/draw-modes.hpp
)

set(TCA_ENGINE_RENDERING_TYPES_SOURCE_FILES
  private/color-conversions.cpp
)

add_library(tca-engine-rendering-types STATIC ${TCA_ENGINE_RENDERING_TYPES_HEADER_FILES} ${TCA_ENGINE_RENDERING_TYPES_SOURCE_FILES})
target_include_directories(tca-engine-rendering-types PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(tca-engine-rendering-types PUBLIC
  tca-engine-core
  TCAEngine::compile_options
)
add_library(TCAEngine::rendering::types ALIAS tca-engine-rendering-types)
