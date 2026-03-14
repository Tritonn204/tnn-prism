cmake_minimum_required(VERSION 3.14)
project(prefix_sum_example LANGUAGES CXX)

# -- Option 1: local checkout (for development) --
# add_subdirectory(../../ tnn-prism)

# -- Option 2: CPM (for consumers) --
# include(cmake/CPM.cmake)
# CPMAddPackage("gh:user/tnn-prism@1.0")

# For this in-tree example, use the parent project directly
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../.. tnn-prism-build)

include(SimdTiers)

# Generate SIMD tier sources from the spec
simd_tiers_generate(
  SPEC   ${CMAKE_CURRENT_SOURCE_DIR}/prefix_sum.spec.cpp
  OUTDIR ${CMAKE_CURRENT_BINARY_DIR}/simd_sources
  OUTPUT_SOURCES  prefix_sum_generated
)

add_executable(prefix_sum_example
  main.cpp
  ${prefix_sum_generated}
)

target_link_libraries(prefix_sum_example PRIVATE tnn::prism)
target_include_directories(prefix_sum_example PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/simd_sources)
