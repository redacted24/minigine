# thirdparty cmake
find_package(SDL3 REQUIRED)
find_package(glm REQUIRED)
find_package(Freetype REQUIRED)

# SPDLOG
set(SPDLOG_USE_EXTERNAL_FMT OFF)
add_subdirectory(spdlog)
# Disable clang-tidy for spdlog
set_target_properties(spdlog PROPERTIES
    CXX_CLANG_TIDY ""
    C_CLANG_TIDY ""
)

# PhysX
set(PHYSX_BUILD_TYPE "checked" CACHE STRING "The build type of PhysX")
set_property(CACHE PHYSX_BUILD_TYPE PROPERTY STRINGS debug checked profile release)

if(NOT CMAKE_BUILD_TYPE)
    if(PHYSX_BUILD_TYPE STREQUAL "debug" OR PHYSX_BUILD_TYPE STREQUAL "checked")
        set(CMAKE_BUILD_TYPE "Debug")
    endif()
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    message("Building snippet in debug with PhysX ${PHYSX_BUILD_TYPE} configuration")
    add_compile_definitions(_DEBUG)
else()
    message("Building snippet in release configuration with PhysX ${PHYSX_BUILD_TYPE} configuration")
    add_compile_definitions(NDEBUG)
endif()

# Library
add_library(thirdparty)

target_link_directories(thirdparty
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/physx/bin/linux.x86_64/${PHYSX_BUILD_TYPE}"
)

target_include_directories(thirdparty
    PUBLIC
        ./
        ./physx/include
)

target_sources(thirdparty
    PRIVATE
        glad/glad.c
        stb_image/stb_image.cc
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS
            ./
        FILES
            glad/glad.h
            stb_image/stb_image.h
            KHR/khrplatform.h
            json/json.hpp
)

# Thirdparty vendors
target_link_libraries(thirdparty
    GL
    X11
    pthread
    Xrandr
    Xi
    dl
    SDL3::SDL3
    spdlog::spdlog
    Freetype::Freetype
    # PhysX
    -Wl,--start-group
    PhysXExtensions_static_64
    PhysX_static_64
    PhysXPvdSDK_static_64
    PhysXCommon_static_64
    PhysXFoundation_static_64
    -Wl,--end-group
)
