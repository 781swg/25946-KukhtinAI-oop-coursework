cmake_minimum_required(VERSION 3.14)
project(ATMSimulator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(BUILD_ATM_MOCKUP "Build the C++ ATM interface using SDL2" OFF)
option(BUILD_TESTS "Build unit and scenario tests" OFF)
option(ENABLE_COVERAGE "Collect LLVM source-based coverage (Clang)" OFF)
option(ENABLE_SANITIZERS "Enable address and undefined behaviour checks" OFF)

if(ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "ENABLE_COVERAGE requires Clang or AppleClang")
    endif()
    add_link_options(-fprofile-instr-generate)
endif()
if(ENABLE_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        message(FATAL_ERROR "Sanitizers require Clang or GCC")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(atm_core account.cpp bank.cpp atm.cpp transaction.cpp atm_interface.cpp)
target_include_directories(atm_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(MSVC)
    target_compile_options(atm_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(atm_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(atm_simulator main.cpp)
target_link_libraries(atm_simulator PRIVATE atm_core)

if(BUILD_ATM_MOCKUP)
    find_package(SDL2 CONFIG REQUIRED)
    add_library(atm_view atm_view.cpp)
    target_link_libraries(atm_view PUBLIC atm_core SDL2::SDL2)
    add_executable(atm_mockup atm_mockup.cpp)
    if(TARGET SDL2::SDL2main)
        target_link_libraries(atm_mockup PRIVATE SDL2::SDL2main)
    endif()
    target_link_libraries(atm_mockup PRIVATE atm_view)
endif()

if(BUILD_TESTS)
    enable_testing()
    find_package(GTest CONFIG QUIET)
    if(NOT TARGET GTest::gtest_main)
        include(FetchContent)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_executable(atm_tests tests/test_atm.cpp tests/test_interface.cpp tests/test_model.cpp tests/test_scenarios.cpp)
    target_link_libraries(atm_tests PRIVATE atm_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(atm_tests)
    if(BUILD_ATM_MOCKUP)
        add_executable(atm_view_tests tests/test_view.cpp)
        target_link_libraries(atm_view_tests PRIVATE atm_view GTest::gtest_main)
        gtest_discover_tests(atm_view_tests)
    endif()
endif()

find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    set(DOXYGEN_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/docs)
    configure_file(Doxyfile.in Doxyfile @ONLY)
    add_custom_target(docs
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating HTML documentation")
endif()
find_package(Python3 COMPONENTS Interpreter QUIET)
if(BUILD_TESTS AND Python3_FOUND AND DOXYGEN_FOUND)
    add_custom_target(report
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_report.py
            --build-dir ${CMAKE_CURRENT_BINARY_DIR}
        DEPENDS atm_tests atm_simulator docs
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Running scenarios, measuring coverage and generating report")
    if(BUILD_ATM_MOCKUP)
        add_dependencies(report atm_view_tests atm_mockup)
    endif()
endif()

# Instrument application code and test callers so inline methods have consistent counters.
# The report excludes test sources and third-party libraries.
if(ENABLE_COVERAGE)
    foreach(target atm_core atm_simulator atm_view atm_mockup atm_tests atm_view_tests)
        if(TARGET ${target})
            target_compile_options(${target} PRIVATE -O0 -g -fprofile-instr-generate -fcoverage-mapping)
        endif()
    endforeach()
endif()
