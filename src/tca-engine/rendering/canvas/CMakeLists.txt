# Copyright (c) 2026-2027 Andrea Ballestrazzi
# SPDX-License-Identifier: MIT

# The public 2D drawing API: what a game records its shapes with. INTERFACE until its first .cpp,
# since a STATIC library needs at least one source.
add_library(tca-engine-rendering-canvas INTERFACE)
target_include_directories(tca-engine-rendering-canvas INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(tca-engine-rendering-canvas INTERFACE
  tca-engine-core
  TCAEngine::compile_options
  TCAEngine::rendering::types
)
add_library(TCAEngine::rendering::canvas ALIAS tca-engine-rendering-canvas)
