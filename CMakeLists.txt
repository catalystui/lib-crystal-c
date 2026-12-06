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
option(CATALYST_CRYSTAL_USE_INSTALLED_CORE "Consume an installed catalyst-core package" OFF)
# Core CATTRLIB synchronization draft (lib-core-c PR #3).
set(CATALYST_CORE_REVISION "v1.0.0-beta.6" CACHE STRING "Core source revision")
if(NOT TARGET Catalyst::catalyst)
    if(CATALYST_CRYSTAL_USE_INSTALLED_CORE)
        find_package(catalyst-core 1.0.0 EXACT CONFIG REQUIRED GLOBAL)
    else()
        include(FetchContent)
        set(CORE_FETCH_OPTIONS EXCLUDE_FROM_ALL)
        if(CATALYST_CORE_INSTALL)
            set(CORE_FETCH_OPTIONS "")
        endif()
        FetchContent_Declare(
            catalyst-core
            GIT_REPOSITORY https://github.com/catalystui/lib-core-c.git
            GIT_TAG "${CATALYST_CORE_REVISION}"
            GIT_SUBMODULES cmake
            ${CORE_FETCH_OPTIONS}
        )
        FetchContent_MakeAvailable(catalyst-core)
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
if(TARGET_PLATFORM_WIN32)
    set(CRYDPLIB_PLATFORM_SOURCE src/crydplib.win32.cpp)
elseif(TARGET_PLATFORM_DARWIN)
    set(CRYDPLIB_PLATFORM_SOURCE src/crydplib.darwin.mm)
elseif(TARGET_PLATFORM_LINUX)
    set(CRYDPLIB_PLATFORM_SOURCE src/crydplib.linux.cpp)
    # Reuse parent-provided Aether targets or resolve a pinned source revision.
    set(CATALYST_AETHER_REVISION "4227b93bdb2da4b8052af7fe749e89f535ffac42" CACHE STRING "Aether source revision")
    if(NOT TARGET Catalyst::athid_static AND NOT TARGET Catalyst::athid_shared)
        include(FetchContent)
        set(AETHER_FETCH_OPTIONS EXCLUDE_FROM_ALL)
        if(CATALYST_AETHER_INSTALL)
            set(AETHER_FETCH_OPTIONS "")
        endif()
        FetchContent_Declare(
            catalyst-aether
            GIT_REPOSITORY https://github.com/catalystui/lib-aether-c.git
            GIT_TAG "${CATALYST_AETHER_REVISION}"
            GIT_SUBMODULES cmake
            ${AETHER_FETCH_OPTIONS}
        )
        FetchContent_MakeAvailable(catalyst-aether)
    endif()
    foreach(DEPENDENCY Catalyst::athid_static Catalyst::athid_shared)
        if(NOT TARGET ${DEPENDENCY})
            message(FATAL_ERROR "Crystal requires the target ${DEPENDENCY}.")
        endif()
    endforeach()
    find_package(X11 QUIET)
endif()

add_library(crydplib_shared SHARED)
add_library(crydplib_static STATIC)
configure_target(
    NAME crydp
    TARGETS crydplib_shared crydplib_static
    SOURCES
        src/crydplib.cpp
        src/crydplib.internal.hpp
        ${CRYDPLIB_PLATFORM_SOURCE}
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
    elseif(TARGET_PLATFORM_LINUX)
        target_link_libraries(${TARGET_NAME} PRIVATE Catalyst::athid_${KIND})
        if(TARGET X11::X11 AND TARGET X11::Xrandr)
            target_compile_definitions(${TARGET_NAME} PRIVATE CRYDPLIB_HAS_X11=1)
            if(NOT TARGET Catalyst::catcv_${KIND})
                message(FATAL_ERROR "Crystal requires the target Catalyst::catcv_${KIND} for X11 capture.")
            endif()
            target_link_libraries(${TARGET_NAME} PRIVATE Catalyst::catcv_${KIND} X11::X11 X11::Xrandr)
        else()
            target_compile_definitions(${TARGET_NAME} PRIVATE CRYDPLIB_HAS_X11=0)
        endif()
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
    elseif(TARGET_PLATFORM_DARWIN)
        target_link_libraries(test_crydplib PRIVATE "-framework CoreGraphics")
    endif()
endif()

# Desktop backends are independent; a consumer links exactly one variant.
set(CRYWNLIB_DESKTOP OFF)
if((TARGET_PLATFORM_WIN32 OR TARGET_PLATFORM_DARWIN OR TARGET_PLATFORM_LINUX) AND NOT ANDROID AND NOT IOS)
    set(CRYWNLIB_DESKTOP ON)
endif()
option(CATALYST_CRYSTAL_BUILD_SDL3_WINDOW "Build the SDL3 desktop window module" ${CRYWNLIB_DESKTOP})
option(CATALYST_CRYSTAL_BUILD_GLFW3_WINDOW "Build the GLFW3 desktop window module" ${CRYWNLIB_DESKTOP})
option(CATALYST_CRYSTAL_GLFW3_NULL "Use GLFW's headless null platform for verification" OFF)
if(CATALYST_CRYSTAL_GLFW3_NULL AND NOT CATALYST_CRYSTAL_BUILD_GLFW3_WINDOW)
    message(FATAL_ERROR "Crystal's GLFW3 null platform requires the GLFW3 window module.")
endif()


function(configure_crywn_backend BACKEND BACKEND_TARGET)
    add_library(crywnlib_${BACKEND}_shared SHARED)
    add_library(crywnlib_${BACKEND}_static STATIC)
    configure_target(
        NAME crywn_${BACKEND}
        TARGETS crywnlib_${BACKEND}_shared crywnlib_${BACKEND}_static
        SOURCES src/crywnlib.cpp src/crywnlib.internal.hpp src/${BACKEND}/crywnlib.cpp
    )
    set_target_properties(crywnlib_${BACKEND}_shared PROPERTIES CXX_VISIBILITY_PRESET hidden)
    target_compile_definitions(crywnlib_${BACKEND}_shared PRIVATE CRYWNLIB_EXPORTS INTERFACE CRYWNLIB_USE_DLL)
    foreach(KIND shared static)
        set(TARGET_NAME "crywnlib_${BACKEND}_${KIND}")
        target_include_directories(${TARGET_NAME} PUBLIC "${PROJECT_SOURCE_DIR}/include")
        target_link_libraries(${TARGET_NAME} PUBLIC Catalyst::cattr_${KIND} Catalyst::crydp_${KIND})
        target_link_libraries(${TARGET_NAME} PRIVATE Catalyst::catmm_${KIND} ${BACKEND_TARGET})
        set_property(TARGET ${TARGET_NAME} PROPERTY INTERFACE_CRYWNLIB_BACKEND ${BACKEND})
        set_property(TARGET ${TARGET_NAME} APPEND PROPERTY COMPATIBLE_INTERFACE_STRING CRYWNLIB_BACKEND)
        add_library(Catalyst::crywn_${BACKEND}_${KIND} ALIAS ${TARGET_NAME})
    endforeach()
endfunction()

if(CATALYST_CRYSTAL_BUILD_SDL3_WINDOW)
    if(NOT CRYWNLIB_DESKTOP)
        message(FATAL_ERROR "Crystal's SDL3 window module currently requires a desktop platform.")
    endif()
    include(FetchContent)
    set(SDL_TESTS OFF)
    set(SDL_EXAMPLES OFF)
    set(SDL_INSTALL OFF)
    set(SDL_TEST_LIBRARY OFF)
    set(SDL_SHARED OFF)
    set(SDL_STATIC ON)
    FetchContent_Declare(
        crystal-sdl3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG f00dc919ca35b9756316e86c4777392de442f9b2
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(crystal-sdl3)
    set_target_properties(SDL3-static PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
    target_compile_definitions(SDL3-static PRIVATE SDL_DECLSPEC=)
    configure_crywn_backend(sdl3 SDL3::SDL3-static)
    target_compile_definitions(crywnlib_sdl3_static PUBLIC CRYWNLIB_SDL3_ATTENTION=1)
    target_compile_definitions(crywnlib_sdl3_shared PUBLIC CRYWNLIB_SDL3_ATTENTION=1)
endif()

if(CATALYST_CRYSTAL_BUILD_GLFW3_WINDOW)
    if(NOT CRYWNLIB_DESKTOP)
        message(FATAL_ERROR "Crystal's GLFW3 window module currently requires a desktop platform.")
    endif()
    include(FetchContent)
    set(GLFW_LIBRARY_TYPE STATIC)
    set(GLFW_BUILD_EXAMPLES OFF)
    set(GLFW_BUILD_TESTS OFF)
    set(GLFW_BUILD_DOCS OFF)
    set(GLFW_INSTALL OFF)
    if(CATALYST_CRYSTAL_GLFW3_NULL)
        set(GLFW_BUILD_X11 OFF)
        set(GLFW_BUILD_WAYLAND OFF)
    endif()
    FetchContent_Declare(
        crystal-glfw3
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 7b6aead9fb88b3623e3b3725ebb42670cbe4c579
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(crystal-glfw3)
    set_target_properties(glfw PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
    configure_crywn_backend(glfw3 glfw)
    foreach(KIND shared static)
        if(TARGET_PLATFORM_DARWIN)
            target_sources(crywnlib_glfw3_${KIND} PRIVATE src/glfw3/crywnlib.darwin.mm)
        endif()
        target_compile_definitions(crywnlib_glfw3_${KIND} PRIVATE
            CRYWNLIB_GLFW_OPENGL=1
            CRYWNLIB_GLFW3_NULL=$<BOOL:${CATALYST_CRYSTAL_GLFW3_NULL}>
            CRYWNLIB_GLFW3_X11=$<BOOL:${GLFW_BUILD_X11}>
            CRYWNLIB_GLFW3_WAYLAND=$<BOOL:${GLFW_BUILD_WAYLAND}>
        )
        if(GLFW_BUILD_X11)
            target_include_directories(crywnlib_glfw3_${KIND} PRIVATE "${X11_X11_INCLUDE_PATH}" "${X11_Xrandr_INCLUDE_PATH}")
        endif()
    endforeach()
endif()
