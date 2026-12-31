# Copyright (c) 2026 Andrea Ballestrazzi
# SPDX-License-Identifier: MIT

# The GPU-ready form of what a canvas records: vertices, indices and draw commands. Internal: only
# the renderer links it, so it stays out of the tca-engine-rendering group and no public header may
# include it. INTERFACE until its first .cpp, since a STATIC library needs at least one source.
add_library(tca-engine-rendering-geometry INTERFACE)
target_include_directories(tca-engine-rendering-geometry INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(tca-engine-rendering-geometry INTERFACE
  tca-engine-core
  TCAEngine::compile_options
  TCAEngine::rendering::canvas
  TCAEngine::rendering::types
)
add_library(TCAEngine::rendering::geometry ALIAS tca-engine-rendering-geometry)
