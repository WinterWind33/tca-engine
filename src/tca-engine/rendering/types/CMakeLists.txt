# Copyright (c) 2026-2027 Andrea Ballestrazzi
# SPDX-License-Identifier: MIT

set(_TCAERT_INCLUDE_DIR include/rendering/types)

set(TCA_ENGINE_RENDERING_TYPES_HEADER_FILES

  # TODO: Remove these once milesone is done.
  include/rendering/colors.hpp
  ${_TCAERT_INCLUDE_DIR}/colors.hpp
)

add_library(tca-engine-rendering-types INTERFACE ${TCA_ENGINE_RENDERING_TYPES_HEADER_FILES})
target_include_directories(tca-engine-rendering-types INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(tca-engine-rendering-types INTERFACE
  tca-engine-core
  TCAEngine::compile_options
)
add_library(TCAEngine::rendering::types ALIAS tca-engine-rendering-types)
