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
