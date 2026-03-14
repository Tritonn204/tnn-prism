cmake_minimum_required(VERSION 3.14)
project(tnn-prism VERSION 1.0.0 LANGUAGES NONE)

# Header-only interface library for compile macros (TNN_SECTION, TNN_TARGET_CLONE, etc.)
add_library(tnn-prism INTERFACE)
add_library(tnn::prism ALIAS tnn-prism)
target_include_directories(tnn-prism INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Make the cmake module available to consumers
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} PARENT_SCOPE)

# Store our script path so SimdTiers.cmake can find gen_tiers.py
set(TNN_PRISM_SCRIPTS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/scripts" CACHE INTERNAL
    "Path to tnn-prism scripts (gen_tiers.py)")
