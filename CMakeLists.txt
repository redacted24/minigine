cmake_minimum_required(VERSION 3.23)
cmake_policy(SET CMP0135 NEW) # fix for setting file timestamps on extraction for googletest

project(minigine)

# fix for project using ovstage's bundled libstdc++ instead of system libstdc++.
# now forces system
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-rpath,/usr/lib")
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_CLANG_TIDY "clang-tidy;--warnings-as-errors=*")
set(CMAKE_DEBUG_POSTFIX "_debug")

add_compile_definitions(
    SPDLOG_ACTIVE_LEVEL=SPDLOG_DEBUG
)

# Google Test
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
FetchContent_MakeAvailable(googletest)

add_subdirectory(thirdparty)
add_subdirectory(core)
add_subdirectory(drivers)
add_subdirectory(tests)
add_subdirectory(main)
