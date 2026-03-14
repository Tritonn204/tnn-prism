# SimdTiers.cmake -- Generate per-SIMD-tier translation units from .spec.cpp files.
#
# Part of tnn-prism: https://github.com/user/tnn-prism
#
# Usage (after CPMAddPackage or add_subdirectory):
#
#   include(SimdTiers)
#   simd_tiers_generate(
#     SPEC   src/crypto/myalgo/myalgo.spec.cpp
#     OUTDIR src/crypto/myalgo/simd_sources
#     OUTPUT_SOURCES  my_generated_srcs   # variable name to append generated .cpp files
#   )
#
# The generated files are added as dependencies so they rebuild when the spec changes.
# The output directory is created automatically.

# Find a working Python interpreter
if(NOT SIMD_TIERS_PYTHON)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_FOUND)
        set(SIMD_TIERS_PYTHON "${Python3_EXECUTABLE}" CACHE FILEPATH "Python for gen_tiers.py")
    else()
        find_program(SIMD_TIERS_PYTHON NAMES py py3 python3 python)
    endif()
    if(NOT SIMD_TIERS_PYTHON)
        message(FATAL_ERROR "SimdTiers: No Python found. Set SIMD_TIERS_PYTHON.")
    endif()
    message(STATUS "SimdTiers: using '${SIMD_TIERS_PYTHON}'")
endif()

function(simd_tiers_generate)
    cmake_parse_arguments(ARG "" "SPEC;OUTDIR;OUTPUT_SOURCES" "" ${ARGN})

    if(NOT ARG_SPEC)
        message(FATAL_ERROR "simd_tiers_generate: SPEC is required")
    endif()
    if(NOT ARG_OUTDIR)
        message(FATAL_ERROR "simd_tiers_generate: OUTDIR is required")
    endif()
    if(NOT ARG_OUTPUT_SOURCES)
        message(FATAL_ERROR "simd_tiers_generate: OUTPUT_SOURCES is required")
    endif()

    # Resolve paths -- support both absolute and project-relative
    if(IS_ABSOLUTE "${ARG_SPEC}")
        set(_spec "${ARG_SPEC}")
    else()
        set(_spec "${PROJECT_SOURCE_DIR}/${ARG_SPEC}")
    endif()

    if(IS_ABSOLUTE "${ARG_OUTDIR}")
        set(_outdir "${ARG_OUTDIR}")
    else()
        set(_outdir "${PROJECT_SOURCE_DIR}/${ARG_OUTDIR}")
    endif()

    # Find gen_tiers.py via the cached prism scripts path
    if(TNN_PRISM_SCRIPTS_DIR)
        set(_gen_script "${TNN_PRISM_SCRIPTS_DIR}/gen_tiers.py")
    else()
        # Fallback: look relative to this cmake file
        set(_gen_script "${CMAKE_CURRENT_LIST_DIR}/../scripts/gen_tiers.py")
    endif()

    if(NOT EXISTS "${_gen_script}")
        message(FATAL_ERROR "SimdTiers: gen_tiers.py not found at ${_gen_script}")
    endif()

    # Run the generator at configure time to discover output file names
    execute_process(
        COMMAND ${SIMD_TIERS_PYTHON} "${_gen_script}" --dry-run "${_spec}" "${_outdir}"
        OUTPUT_VARIABLE _gen_files
        ERROR_VARIABLE _gen_err
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE _gen_rc
    )

    if(NOT _gen_rc EQUAL 0)
        message(STATUS "SimdTiers: dry-run failed (rc=${_gen_rc}), trying real run. stderr: ${_gen_err}")
        # Fallback: run generator for real to bootstrap
        execute_process(
            COMMAND ${SIMD_TIERS_PYTHON} "${_gen_script}" "${_spec}" "${_outdir}"
            OUTPUT_VARIABLE _gen_files
            ERROR_VARIABLE _gen_err
            OUTPUT_STRIP_TRAILING_WHITESPACE
            RESULT_VARIABLE _gen_rc
        )
        if(NOT _gen_rc EQUAL 0)
            message(FATAL_ERROR "simd_tiers_generate: gen_tiers.py failed for ${ARG_SPEC}\nstderr: ${_gen_err}")
        endif()
    endif()

    # Convert newline-separated list to cmake list
    string(REPLACE "\n" ";" _gen_list "${_gen_files}")

    # Filter to just .cpp files (skip .gen.h)
    set(_gen_cpps "")
    set(_gen_all "")
    foreach(_f ${_gen_list})
        string(STRIP "${_f}" _f)
        if(_f)
            list(APPEND _gen_all "${_f}")
            if(_f MATCHES "\\.gen\\.cpp$")
                list(APPEND _gen_cpps "${_f}")
            endif()
        endif()
    endforeach()

    # Custom command: re-run generator when spec changes
    add_custom_command(
        OUTPUT ${_gen_all}
        COMMAND ${SIMD_TIERS_PYTHON} "${_gen_script}" "${_spec}" "${_outdir}"
        DEPENDS "${_spec}" "${_gen_script}"
        COMMENT "Generating SIMD tier sources from ${ARG_SPEC}"
        VERBATIM
    )

    # Append generated .cpp files to the caller's variable
    set(${ARG_OUTPUT_SOURCES} ${${ARG_OUTPUT_SOURCES}} ${_gen_cpps} PARENT_SCOPE)
endfunction()
