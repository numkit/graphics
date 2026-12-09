cmake_minimum_required(VERSION 3.21)
project(numkit_graphics VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)

if(NOT TARGET numkit)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../numkit/CMakeLists.txt")
        set(NUMKIT_BUILD_CLI OFF CACHE BOOL "" FORCE)
        set(NUMKIT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../numkit" _deps/numkit)
    else()
        FetchContent_Declare(
            numkit_core
            GIT_REPOSITORY https://github.com/numkit/numkit.git
            GIT_TAG main
        )
        FetchContent_MakeAvailable(numkit_core)
    endif()
endif()

if(NOT TARGET keel::font)
    find_package(keel_font QUIET CONFIG)
    if(TARGET keel::keel_font AND NOT TARGET keel::font)
        add_library(keel::font ALIAS keel::keel_font)
    endif()
endif()
if(NOT TARGET keel::font)
    if(NOT DEFINED FETCHCONTENT_SOURCE_DIR_KEEL_FONT)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../../keelcpp/font/CMakeLists.txt")
            set(FETCHCONTENT_SOURCE_DIR_KEEL_FONT "${CMAKE_CURRENT_SOURCE_DIR}/../../../keelcpp/font" CACHE PATH "")
        elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../keelcpp/font/CMakeLists.txt")
            set(FETCHCONTENT_SOURCE_DIR_KEEL_FONT "${CMAKE_CURRENT_SOURCE_DIR}/../../keelcpp/font" CACHE PATH "")
        endif()
    endif()
    set(KEEL_FONT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        keel_font
        GIT_REPOSITORY https://github.com/keelcpp/font.git
        GIT_TAG        c8e2bc910b363167c5dfe53efdba0306f10baa79
    )
    FetchContent_MakeAvailable(keel_font)
endif()

if(NOT TARGET keel::imagefile)
    find_package(keel_imagefile QUIET CONFIG)
    if(TARGET keel::keel_imagefile AND NOT TARGET keel::imagefile)
        add_library(keel::imagefile ALIAS keel::keel_imagefile)
    endif()
endif()
if(NOT TARGET keel::imagefile)
    if(NOT DEFINED FETCHCONTENT_SOURCE_DIR_KEEL_IMAGEFILE)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../../keelcpp/imagefile/CMakeLists.txt")
            set(FETCHCONTENT_SOURCE_DIR_KEEL_IMAGEFILE "${CMAKE_CURRENT_SOURCE_DIR}/../../../keelcpp/imagefile" CACHE PATH "")
        elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../keelcpp/imagefile/CMakeLists.txt")
            set(FETCHCONTENT_SOURCE_DIR_KEEL_IMAGEFILE "${CMAKE_CURRENT_SOURCE_DIR}/../../keelcpp/imagefile" CACHE PATH "")
        endif()
    endif()
    set(KEEL_IMAGEFILE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        keel_imagefile
        GIT_REPOSITORY https://github.com/keelcpp/imagefile.git
        GIT_TAG        7c9d02c5b098a6e21dc2d05d49abcf243e82fe4c
    )
    FetchContent_MakeAvailable(keel_imagefile)
endif()

file(GLOB_RECURSE NUMKIT_GRAPHICS_SOURCES CONFIGURE_DEPENDS
    "src/graphics/*.cpp"
    "src/register/*.cpp"
)

add_library(numkit_graphics STATIC ${NUMKIT_GRAPHICS_SOURCES})
add_library(numkit::graphics ALIAS numkit_graphics)

target_include_directories(numkit_graphics
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/graphics
        ${CMAKE_CURRENT_SOURCE_DIR}/src/register
)

target_link_libraries(numkit_graphics
    PUBLIC numkit
    PRIVATE numkit_math keel::font keel::imagefile
)

add_library(numkit_graphics_hook OBJECT src/graphics_hook.cpp)
target_include_directories(numkit_graphics_hook PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(numkit_graphics_hook PRIVATE numkit)
target_link_libraries(numkit_graphics INTERFACE $<TARGET_OBJECTS:numkit_graphics_hook>)

add_library(numkit_graphics_c SHARED src/c_api_gfx.cpp)
add_library(numkit::graphics_c ALIAS numkit_graphics_c)
target_compile_definitions(numkit_graphics_c PRIVATE NUMKIT_GFX_C_BUILD=1)
target_include_directories(numkit_graphics_c
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(numkit_graphics_c
    PUBLIC numkit_c
    PRIVATE numkit numkit_graphics
)
if(APPLE)
    set_target_properties(numkit_graphics_c PROPERTIES
        BUILD_RPATH "@loader_path;@loader_path/.."
        INSTALL_RPATH "@loader_path"
    )
elseif(UNIX)
    set_target_properties(numkit_graphics_c PROPERTIES
        BUILD_RPATH "$ORIGIN;$ORIGIN/.."
        INSTALL_RPATH "$ORIGIN"
    )
endif()

if(MSVC)
    target_compile_options(numkit_graphics PRIVATE /W4 /MP /bigobj)
else()
    target_compile_options(numkit_graphics PRIVATE -Wall -Wextra -fPIC)
endif()

option(NUMKIT_GRAPHICS_BUILD_TESTS "Build numkit_graphics unit tests" ON)
if(NUMKIT_GRAPHICS_BUILD_TESTS AND NUMKIT_BUILD_TESTS)
    enable_testing()
    if(NOT TARGET GTest::gtest_main)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.14.0
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(numkit_graphics_test
        tests/cpp_api_test.cpp
        tests/graphics_scene_test.cpp
    )
    target_include_directories(numkit_graphics_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )
    target_link_libraries(numkit_graphics_test PRIVATE numkit_graphics numkit GTest::gtest_main)
    if(MSVC)
        target_compile_options(numkit_graphics_test PRIVATE /W4 /MP /bigobj)
    endif()
    add_test(NAME numkit_graphics_test COMMAND numkit_graphics_test)

    add_executable(numkit_graphics_c_test tests/graphics_c_api_test.cpp)
    target_link_libraries(numkit_graphics_c_test PRIVATE numkit_graphics_c numkit_c GTest::gtest_main)
    if(MSVC)
        target_compile_options(numkit_graphics_c_test PRIVATE /W4 /MP /bigobj)
    endif()
    add_test(NAME numkit_graphics_c_test COMMAND numkit_graphics_c_test)
endif()
