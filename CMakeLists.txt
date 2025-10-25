cmake_minimum_required(VERSION 3.13)
project(FactorySlicer VERSION 0.1.0)

# C++17 required
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Default to Release build
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    message(STATUS "No build type selected, default to Release")
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type (default Release)" FORCE)
endif()

# macOS deployment target
if (APPLE)
    if (NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.3" CACHE STRING "Minimum OS X deployment version" FORCE)
    endif()
    message(STATUS "CMAKE_OSX_DEPLOYMENT_TARGET: ${CMAKE_OSX_DEPLOYMENT_TARGET}")
endif()

# Add CMake modules path
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules")

# Git commit hash
find_package(Git)
if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(
        COMMAND ${GIT_EXECUTABLE} log -1 --format=%h
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_COMMIT_HASH
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    add_definitions("-DGIT_COMMIT_HASH=\"${GIT_COMMIT_HASH}\"")
else()
    add_definitions("-DGIT_COMMIT_HASH=\"unknown\"")
endif()

# Options
option(FACTORY_SLICER_STATIC "Link with static libraries" ON)
option(FACTORY_SLICER_USE_ORCA_DEPS "Use OrcaSlicer built dependencies" ON)

# If using OrcaSlicer deps, set CMAKE_PREFIX_PATH
if (FACTORY_SLICER_USE_ORCA_DEPS)
    if (APPLE)
        # Detect architecture
        if (NOT CMAKE_OSX_ARCHITECTURES OR CMAKE_OSX_ARCHITECTURES STREQUAL "")
            execute_process(
                COMMAND uname -m
                OUTPUT_VARIABLE DETECTED_ARCH
                OUTPUT_STRIP_TRAILING_WHITESPACE
            )
            set(ORCA_ARCH ${DETECTED_ARCH})
        else()
            set(ORCA_ARCH ${CMAKE_OSX_ARCHITECTURES})
        endif()

        set(ORCA_DEPS_PATH "$ENV{HOME}/Projects/OrcaSlicer/deps/build/${ORCA_ARCH}/OrcaSlicer_dep/usr/local")

        if (EXISTS "${ORCA_DEPS_PATH}")
            message(STATUS "Using OrcaSlicer dependencies from: ${ORCA_DEPS_PATH}")
            set(CMAKE_PREFIX_PATH "${ORCA_DEPS_PATH}" ${CMAKE_PREFIX_PATH})
        else()
            message(WARNING "OrcaSlicer dependencies not found at: ${ORCA_DEPS_PATH}")
            message(WARNING "Please build OrcaSlicer dependencies first with: cd ~/Projects/OrcaSlicer && ./build_release_macos.sh -d")
        endif()
    elseif(UNIX)
        set(ORCA_DEPS_PATH "$ENV{HOME}/Projects/OrcaSlicer/deps/build/destdir/usr/local")
        if (EXISTS "${ORCA_DEPS_PATH}")
            set(CMAKE_PREFIX_PATH "${ORCA_DEPS_PATH}" ${CMAKE_PREFIX_PATH})
        endif()
    endif()
endif()

# Find required packages
find_package(Boost REQUIRED COMPONENTS system filesystem log locale)
find_package(TBB REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(EXPAT REQUIRED)
find_package(PNG REQUIRED)
find_package(ZLIB REQUIRED)
find_package(JPEG REQUIRED)

# CGAL (required for mesh operations)
set(CGAL_DO_NOT_WARN_ABOUT_CMAKE_BUILD_TYPE ON CACHE BOOL "" FORCE)
if (FACTORY_SLICER_STATIC)
    set(CGAL_Boost_USE_STATIC_LIBS ON CACHE BOOL "" FORCE)
endif()
cmake_policy(PUSH)
cmake_policy(SET CMP0011 NEW)
find_package(CGAL REQUIRED)
find_package(OpenCV REQUIRED core)
cmake_policy(POP)

# OpenCASCADE (for STEP file support)
set(OpenCASCADE_DIR "${CMAKE_PREFIX_PATH}/lib/cmake/occt")
find_package(OpenCASCADE QUIET)

# OpenVDB (optional, for advanced features)
find_package(OpenVDB QUIET)
if (TARGET OpenVDB::openvdb)
    message(STATUS "OpenVDB found - advanced features enabled")
    set(HAVE_OPENVDB TRUE)
else()
    message(STATUS "OpenVDB not found - building without advanced features")
    set(HAVE_OPENVDB FALSE)
endif()

# libnoise
find_package(libnoise REQUIRED)

# Version file for libslic3r
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/src/libslic3r/libslic3r_version.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/libslic3r_version.h
    @ONLY
)

# =============================================================================
# libslic3r library
# =============================================================================

# Collect all libslic3r sources
file(GLOB_RECURSE LIBSLIC3R_SOURCES
    "src/libslic3r/*.cpp"
    "src/libslic3r/*.hpp"
    "src/libslic3r/*.h"
)

# Exclude GUI-specific files (if any leaked in)
list(FILTER LIBSLIC3R_SOURCES EXCLUDE REGEX ".*GUI/.*")

# Add platform-specific sources
if (APPLE)
    file(GLOB APPLE_SOURCES
        "src/libslic3r/MacUtils.mm"
        "src/libslic3r/Format/ModelIO.mm"
    )
    list(APPEND LIBSLIC3R_SOURCES ${APPLE_SOURCES})
endif()

# OpenVDB sources (if available)
if (HAVE_OPENVDB)
    list(APPEND LIBSLIC3R_SOURCES
        src/libslic3r/OpenVDBUtils.cpp
        src/libslic3r/OpenVDBUtils.hpp
    )
endif()

# Create libslic3r library
add_library(libslic3r STATIC ${LIBSLIC3R_SOURCES})
target_compile_definitions(libslic3r PUBLIC -DUSE_TBB -DTBB_USE_CAPTURED_EXCEPTION=0)

# Include directories
target_include_directories(libslic3r
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/libslic3r
    PUBLIC ${CMAKE_CURRENT_BINARY_DIR}
    SYSTEM PUBLIC ${EXPAT_INCLUDE_DIRS}
)

# OCCT libraries (if found)
if (OpenCASCADE_FOUND)
    set(OCCT_LIBS
        TKXDESTEP TKSTEP TKSTEP209 TKSTEPAttr TKSTEPBase
        TKXCAF TKXSBase TKVCAF TKCAF TKLCAF TKCDF
        TKV3d TKService TKMesh TKBO TKPrim TKHLR
        TKShHealing TKTopAlgo TKGeomAlgo TKBRep
        TKGeomBase TKG3d TKG2d TKMath TKernel
    )
    target_include_directories(libslic3r SYSTEM PUBLIC ${OpenCASCADE_INCLUDE_DIR})
    target_compile_definitions(libslic3r PUBLIC -DHAVE_OCCT)
endif()

# =============================================================================
# libslic3r_cgal - CGAL-dependent operations
# =============================================================================

add_library(libslic3r_cgal STATIC
    src/libslic3r/CutSurface.cpp
    src/libslic3r/IntersectionPoints.cpp
    src/libslic3r/MeshBoolean.cpp
    src/libslic3r/TryCatchSignal.cpp
    src/libslic3r/Triangulation.cpp
)

target_include_directories(libslic3r_cgal PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/libslic3r
    ${CMAKE_CURRENT_BINARY_DIR}
)

# Handle CGAL compile options properly
get_target_property(_cgal_tgt CGAL::CGAL ALIASED_TARGET)
if (NOT TARGET ${_cgal_tgt})
    set(_cgal_tgt CGAL::CGAL)
endif()

get_target_property(_opts ${_cgal_tgt} INTERFACE_COMPILE_OPTIONS)
if (_opts)
    set(_opts_bad "${_opts}")
    set(_opts_good "${_opts}")
    list(FILTER _opts_bad INCLUDE REGEX frounding-math)
    list(FILTER _opts_good EXCLUDE REGEX frounding-math)
    set_target_properties(${_cgal_tgt} PROPERTIES INTERFACE_COMPILE_OPTIONS "${_opts_good}")
    target_compile_options(libslic3r_cgal PRIVATE "${_opts_bad}")
endif()

target_link_libraries(libslic3r_cgal PRIVATE ${_cgal_tgt} Eigen3::Eigen Boost::system)

# =============================================================================
# Link all dependencies to libslic3r
# =============================================================================

target_link_libraries(libslic3r
    PUBLIC
        Boost::system
        Boost::filesystem
        Boost::log
        Boost::locale
        TBB::tbb
        Eigen3::Eigen
    PRIVATE
        ${EXPAT_LIBRARIES}
        libslic3r_cgal
        PNG::PNG
        JPEG::JPEG
        ZLIB::ZLIB
        opencv_core
        noise::noise
)

# Platform-specific libraries
if (NOT WIN32)
    find_package(Freetype REQUIRED)
    find_package(OpenSSL REQUIRED)
    target_link_libraries(libslic3r PRIVATE
        ${FREETYPE_LIBRARIES}
        OpenSSL::Crypto
    )
    if (NOT APPLE)
        find_package(Fontconfig REQUIRED)
        target_link_libraries(libslic3r PRIVATE Fontconfig::Fontconfig)
    endif()
endif()

if (APPLE)
    find_library(FOUNDATION Foundation REQUIRED)
    target_link_libraries(libslic3r PRIVATE ${FOUNDATION})

    # ModelIO framework (optional, for enhanced model loading)
    find_library(MODELIO ModelIO QUIET)
    if (MODELIO)
        target_link_libraries(libslic3r PRIVATE ${MODELIO})
    endif()
endif()

if (WIN32)
    target_link_libraries(libslic3r PRIVATE Psapi.lib)
endif()

# OCCT libraries
if (OpenCASCADE_FOUND)
    target_link_libraries(libslic3r PRIVATE ${OCCT_LIBS})
endif()

# OpenVDB
if (HAVE_OPENVDB)
    target_link_libraries(libslic3r PRIVATE OpenVDB::openvdb)
    target_compile_definitions(libslic3r PRIVATE -DHAVE_OPENVDB)
endif()

# =============================================================================
# CLI executable
# =============================================================================

add_executable(factory-slicer src/main.cpp)

target_link_libraries(factory-slicer PRIVATE libslic3r)

target_include_directories(factory-slicer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
)

# =============================================================================
# Installation
# =============================================================================

install(TARGETS factory-slicer
    RUNTIME DESTINATION bin
)

# Install profiles
install(DIRECTORY profiles/
    DESTINATION share/factory-slicer/profiles
    OPTIONAL
)

# =============================================================================
# Summary
# =============================================================================

message(STATUS "")
message(STATUS "======================== Factory Slicer Build Configuration ========================")
message(STATUS "Build type:              ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard:            ${CMAKE_CXX_STANDARD}")
if (APPLE)
    message(STATUS "macOS Target:            ${CMAKE_OSX_DEPLOYMENT_TARGET}")
    message(STATUS "Architecture:            ${ORCA_ARCH}")
endif()
message(STATUS "Using Orca deps:         ${FACTORY_SLICER_USE_ORCA_DEPS}")
if (FACTORY_SLICER_USE_ORCA_DEPS AND EXISTS "${ORCA_DEPS_PATH}")
    message(STATUS "Orca deps path:          ${ORCA_DEPS_PATH}")
endif()
message(STATUS "Static linking:          ${FACTORY_SLICER_STATIC}")
message(STATUS "")
message(STATUS "Dependencies:")
message(STATUS "  Boost:                 ${Boost_VERSION}")
message(STATUS "  TBB:                   Found")
message(STATUS "  Eigen3:                Found")
message(STATUS "  CGAL:                  Found")
message(STATUS "  OpenCV:                Found")
message(STATUS "  OpenCASCADE:           ${OpenCASCADE_FOUND}")
message(STATUS "  OpenVDB:               ${HAVE_OPENVDB}")
message(STATUS "")
if (GIT_FOUND)
    message(STATUS "Git commit:              ${GIT_COMMIT_HASH}")
endif()
message(STATUS "=====================================================================================")
message(STATUS "")
