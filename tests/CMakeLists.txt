find_package(GTest CONFIG QUIET)
if(NOT TARGET GTest::gtest_main)
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()
add_executable(atm_tests
    core/test_atm.cpp
    core/test_model.cpp
    interface/test_interface.cpp
    scenarios/test_scenarios.cpp)
set_target_properties(atm_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
target_link_libraries(atm_tests PRIVATE atm_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(atm_tests)
if(BUILD_ATM_MOCKUP)
    add_executable(atm_view_tests interface/test_view.cpp)
    set_target_properties(atm_view_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
    target_link_libraries(atm_view_tests PRIVATE atm_view GTest::gtest_main)
    gtest_discover_tests(atm_view_tests)
endif()
