cmake_minimum_required(VERSION 3.16)

project(desktop-pokedex
    VERSION 0.1.0
    DESCRIPTION "Native desktop Pokédex powered by PokéAPI"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Sources are UTF-8; tell MSVC so it doesn't fall back to the ANSI codepage.
if(MSVC)
    add_compile_options(/utf-8)
endif()

# --- Dependencies -----------------------------------------------------------
find_package(wxWidgets REQUIRED COMPONENTS core base)
find_package(CURL REQUIRED)

# RapidJSON is header-only: try config mode first, then fall back to a search.
find_package(RapidJSON QUIET)
if(NOT RapidJSON_FOUND)
    find_path(RAPIDJSON_INCLUDE_DIR rapidjson/rapidjson.h
        HINTS ENV RAPIDJSON_INCLUDE_DIR)
    if(NOT RAPIDJSON_INCLUDE_DIR)
        message(FATAL_ERROR
            "RapidJSON not found. Install it (vcpkg install rapidjson / "
            "apt install rapidjson-dev) or set RAPIDJSON_INCLUDE_DIR.")
    endif()
    set(RAPIDJSON_INCLUDE_DIRS ${RAPIDJSON_INCLUDE_DIR})
endif()

include(${wxWidgets_USE_FILE})

# --- Sources ----------------------------------------------------------------
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE PROJECT_HEADERS CONFIGURE_DEPENDS include/*.hpp)

# Windows: build a GUI app (no console window)
if(WIN32)
    set(GUI_TYPE WIN32)
endif()

add_executable(${PROJECT_NAME} ${GUI_TYPE}
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE
    include
    ${RAPIDJSON_INCLUDE_DIRS})

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${wxWidgets_LIBRARIES}
    CURL::libcurl)

# --- Install ----------------------------------------------------------------
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
install(DIRECTORY resources/ DESTINATION share/${PROJECT_NAME})

# --- Tests ------------------------------------------------------------------
option(POKEDEX_BUILD_TESTS "Build unit tests" OFF)
if(POKEDEX_BUILD_TESTS)
    enable_testing()
    find_package(GTest CONFIG REQUIRED)

    # Single test binary: gtest_discover_tests registers each TEST() case with
    # CTest individually, so per-test filtering still works. Test sources and
    # the parsers they exercise are collected by glob; json_utils is header-only
    # and needs no extra source.
    file(GLOB TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)
    file(GLOB PARSE_SOURCES CONFIGURE_DEPENDS src/parse/*.cpp)
    add_executable(pokedex_tests ${TEST_SOURCES} ${PARSE_SOURCES})
    target_include_directories(pokedex_tests PRIVATE include ${RAPIDJSON_INCLUDE_DIRS})
    # NB: do not link GTest::gmock together with GTest::gtest_main here: vcpkg's
    # gmock.dll re-exports its own copy of gtest, which splits the test
    # registry and gtest_main's runner then sees zero tests.
    target_link_libraries(pokedex_tests PRIVATE GTest::gtest GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(pokedex_tests)
endif()
