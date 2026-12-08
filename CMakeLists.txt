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

option(CATALYST_CRYSTAL_BUILD_GLFW_WINDOW "Build the window backend using a supplied GLFW 3.4 library" OFF)
if(CATALYST_CRYSTAL_BUILD_GLFW_WINDOW)
    if(NOT TARGET glfw)
        find_package(glfw3 3.4 CONFIG REQUIRED)
    endif()
    if(TARGET_PLATFORM_DARWIN)
        set(CRYWNLIB_PLATFORM_SOURCE src/crywnlib.darwin.mm)
    elseif(TARGET_PLATFORM_WIN32)
        set(CRYWNLIB_PLATFORM_SOURCE src/crywnlib.win32.cpp)
    elseif(TARGET_PLATFORM_LINUX)
        set(CRYWNLIB_PLATFORM_SOURCE src/crywnlib.linux.cpp)
    endif()
    if(TARGET_PLATFORM_LINUX)
        get_target_property(CRYWNLIB_GLFW_IMPORTED glfw IMPORTED)
        if(CRYWNLIB_GLFW_IMPORTED)
            include(CheckFunctionExists)
            include(CMakePushCheckState)
            cmake_push_check_state(RESET)
            set(CMAKE_REQUIRED_LIBRARIES glfw)
            check_function_exists(glfwGetX11Window CRYWNLIB_GLFW_HAS_X11)
            check_function_exists(glfwGetWaylandWindow CRYWNLIB_GLFW_HAS_WAYLAND)
            cmake_pop_check_state()
        else()
            get_target_property(CRYWNLIB_GLFW_DEFINITIONS glfw COMPILE_DEFINITIONS)
            if("_GLFW_X11" IN_LIST CRYWNLIB_GLFW_DEFINITIONS)
                set(CRYWNLIB_GLFW_HAS_X11 ON)
            endif()
            if("_GLFW_WAYLAND" IN_LIST CRYWNLIB_GLFW_DEFINITIONS)
                set(CRYWNLIB_GLFW_HAS_WAYLAND ON)
            endif()
        endif()
    endif()
    add_library(crywnlib_glfw3_shared SHARED)
    add_library(crywnlib_glfw3_static STATIC)
    configure_target(
        NAME crywn_glfw3
        TARGETS crywnlib_glfw3_shared crywnlib_glfw3_static
        SOURCES src/crywnlib.cpp src/crywnlib.internal.hpp ${CRYWNLIB_PLATFORM_SOURCE}
    )
    target_compile_definitions(crywnlib_glfw3_shared PRIVATE CRYWNLIB_EXPORTS INTERFACE CRYWNLIB_USE_DLL)
    foreach(KIND shared static)
        set(TARGET_NAME "crywnlib_glfw3_${KIND}")
        target_include_directories(${TARGET_NAME} PUBLIC "${PROJECT_SOURCE_DIR}/include")
        target_link_libraries(${TARGET_NAME} PUBLIC Catalyst::catalyst Catalyst::crydp_${KIND} Catalyst::cattr_${KIND} PRIVATE glfw)
        if(TARGET_PLATFORM_LINUX)
            target_compile_definitions(${TARGET_NAME} PRIVATE CRYWNLIB_GLFW_X11=$<BOOL:${CRYWNLIB_GLFW_HAS_X11}> CRYWNLIB_GLFW_WAYLAND=$<BOOL:${CRYWNLIB_GLFW_HAS_WAYLAND}>)
        endif()
        add_library(Catalyst::crywn_glfw3_${KIND} ALIAS ${TARGET_NAME})
    endforeach()
endif()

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
