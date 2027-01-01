# Copyright (c) 2026-2027 Andrea Ballestrazzi
# SPDX-License-Identifier: MIT

# Links the geometry alone: if it ever needed ImGui, or any other part of the renderer, this
# executable would stop building.
add_executable(tca-engine_rendering-geometry_tests
    canvas-geometry.tests.cpp
    primitives.tests.cpp
)

target_link_libraries(tca-engine_rendering-geometry_tests PRIVATE
    TCAEngine::rendering::geometry
    Catch2::Catch2WithMain
    TCAEngine::compile_options
)

catch_discover_tests(tca-engine_rendering-geometry_tests
    WORKING_DIRECTORY $<TARGET_FILE_DIR:tca-engine_rendering-geometry_tests>
)
