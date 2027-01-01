# Copyright (c) 2026-2027 Andrea Ballestrazzi
# SPDX-License-Identifier: MIT

set(_TCAERG_INCLUDE include/rendering/geometry)

# The GPU-ready form of what a canvas records: vertices, indices and draw commands. Internal: only
# the renderer links it, so it stays out of the tca-engine-rendering group and no public header may
# include it. INTERFACE until its first .cpp, since a STATIC library needs at least one source.
set(TCA_ENGINE_RENDERING_GEOMETRY_HEADER_FILES
  ${_TCAERG_INCLUDE}/primitives.hpp
  ${_TCAERG_INCLUDE}/draw-command.hpp
  ${_TCAERG_INCLUDE}/canvas-geometry.hpp
)

add_library(tca-engine-rendering-geometry INTERFACE ${TCA_ENGINE_RENDERING_GEOMETRY_HEADER_FILES})
target_include_directories(tca-engine-rendering-geometry INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(tca-engine-rendering-geometry INTERFACE
  tca-engine-core
  TCAEngine::compile_options
  TCAEngine::rendering::canvas
  TCAEngine::rendering::types
)
add_library(TCAEngine::rendering::geometry ALIAS tca-engine-rendering-geometry)
