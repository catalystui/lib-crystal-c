cmake_minimum_required(VERSION 4.3.0)
project(crystal C CXX)
if(PROJECT_IS_TOP_LEVEL)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()
include("${PROJECT_SOURCE_DIR}/cmake/CMakeInit.cmake" REQUIRED)
metadata("crystal" 1 0 0 "alpha.1" "Cross-platform C ABI library for windowing and system interaction, implementing the Window layer of the CatalystUI model.")
configure("${TARGET_VENDOR}" "${TARGET_SYSTEM}" "${TARGET_ARCHITECTURE}")
define("cmake/CMakeConfig.h" "cmakecfg.h")

# DARWIN platform specifics
if(TARGET_PLATFORM_DARWIN)
    # Enable Objective-C and Objective-C++
    enable_language(OBJC OBJCXX)
endif()

# Reuse a parent's Core targets or resolve the same dependency used by Aether.
option(CATALYST_CRYSTAL_USE_INSTALLED_CORE "Consume an installed CatalystCore package" OFF)
set(CATALYST_CORE_REVISION "79495520f4675ddb167a245b006301319cb1a4a1" CACHE STRING "Core source revision")
if(NOT TARGET Catalyst::catalyst)
    if(CATALYST_CRYSTAL_USE_INSTALLED_CORE)
        find_package(CatalystCore 1.0.0 EXACT CONFIG REQUIRED GLOBAL)
    else()
        include(FetchContent)
        FetchContent_Declare(
            CatalystCore
            GIT_REPOSITORY https://github.com/catalystui/lib-core-c.git
            GIT_TAG "${CATALYST_CORE_REVISION}"
            GIT_SUBMODULES cmake
        )
        FetchContent_MakeAvailable(CatalystCore)
    endif()
endif()
if(NOT TARGET Catalyst::catalyst)
    message(FATAL_ERROR "Crystal requires the Core target Catalyst::catalyst.")
endif()

# CRYDPLIB uses Core allocation and text conversion.
foreach(DEPENDENCY Catalyst::catmm_static Catalyst::catmm_shared Catalyst::catte_static Catalyst::catte_shared)
    if(NOT TARGET ${DEPENDENCY})
        message(FATAL_ERROR "Crystal requires the target ${DEPENDENCY}.")
    endif()
endforeach()

set(CRYDPLIB_PLATFORM_SOURCE src/crydplib.unsupported.cpp)
set(CRYDPLIB_EDID_SOURCE src/crydplib.edid.unsupported.cpp)
if(TARGET_PLATFORM_WIN32)
    set(CRYDPLIB_PLATFORM_SOURCE src/crydplib.win32.cpp)
    set(CRYDPLIB_EDID_SOURCE src/crydplib.edid.win32.cpp)
elseif(TARGET_PLATFORM_DARWIN)
    set(CRYDPLIB_PLATFORM_SOURCE src/crydplib.darwin.mm)
    set(CRYDPLIB_EDID_SOURCE src/crydplib.edid.darwin.cpp)
elseif(TARGET_PLATFORM_LINUX)
    set(CRYDPLIB_EDID_SOURCE src/crydplib.edid.linux.cpp)
    find_package(X11 QUIET)
    if(TARGET X11::X11 AND TARGET X11::Xrandr)
        set(CRYDPLIB_PLATFORM_SOURCE src/crydplib.linux.cpp)
    endif()
endif()

add_library(crydplib_shared SHARED)
add_library(crydplib_static STATIC)
configure_target(
    NAME crydp
    TARGETS crydplib_shared crydplib_static
    SOURCES
        src/crydplib.cpp
        src/crydplib.internal.hpp
        src/crydplib.edid.cpp
        src/crydplib.edid.internal.hpp
        ${CRYDPLIB_PLATFORM_SOURCE}
        ${CRYDPLIB_EDID_SOURCE}
)
target_compile_definitions(crydplib_shared PRIVATE CRYDPLIB_EXPORTS INTERFACE CRYDPLIB_USE_DLL)
foreach(KIND shared static)
    set(TARGET_NAME "crydplib_${KIND}")
    target_include_directories(${TARGET_NAME} PUBLIC "${PROJECT_SOURCE_DIR}/include")
    target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(${TARGET_NAME} PUBLIC Catalyst::catalyst)
    target_link_libraries(${TARGET_NAME} PRIVATE Catalyst::catmm_${KIND} Catalyst::catte_${KIND})
    if(TARGET_PLATFORM_WIN32)
        target_link_libraries(${TARGET_NAME} PRIVATE user32 gdi32 setupapi advapi32)
    elseif(TARGET_PLATFORM_DARWIN)
        target_link_libraries(${TARGET_NAME} PRIVATE "-framework AppKit" "-framework CoreGraphics" "-framework CoreFoundation" "-framework IOKit")
    elseif(CRYDPLIB_PLATFORM_SOURCE STREQUAL "src/crydplib.linux.cpp")
        target_link_libraries(${TARGET_NAME} PRIVATE X11::X11 X11::Xrandr)
    endif()
    add_library(Catalyst::crydp_${KIND} ALIAS ${TARGET_NAME})
endforeach()

option(CATALYST_CRYSTAL_BUILD_TESTS "Build Crystal's standalone verification programs" ${PROJECT_IS_TOP_LEVEL})
if(CATALYST_CRYSTAL_BUILD_TESTS)
    define_test_executables(
        STATIC_DEPENDS
            crydplib_static
        SHARED_DEPENDS
            crydplib_shared
    )
    if(TARGET_PLATFORM_WIN32)
        target_link_libraries(test_crydplib PRIVATE user32)
        target_link_libraries(perf_crydplib PRIVATE user32 setupapi advapi32)
    elseif(TARGET_PLATFORM_DARWIN)
        target_link_libraries(test_crydplib PRIVATE "-framework CoreGraphics")
        target_link_libraries(perf_crydplib PRIVATE "-framework CoreGraphics" "-framework CoreFoundation" "-framework IOKit")
    endif()
endif()
