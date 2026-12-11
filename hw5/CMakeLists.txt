cmake_minimum_required(VERSION 3.25)
project(ui_playground_tests VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CheckCXXSourceCompiles)
check_cxx_source_compiles("
  #include <expected>
  #include <format>
  int main() {
    auto value = std::expected<int, int>{1}.transform([](int number) { return number + 1; });
    return std::format(\"{}\", *value).empty();
  }" HAS_REQUIRED_CXX23)
if(NOT HAS_REQUIRED_CXX23)
  message(FATAL_ERROR "A C++23 standard library with std::expected monadic operations and std::format is required")
endif()

include(FetchContent)
find_package(CURL 7.85 REQUIRED)
find_package(GTest 1.14 QUIET)
if(NOT GTest_FOUND)
  FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()
find_package(nlohmann_json 3.12 QUIET)
if(NOT nlohmann_json_FOUND)
  FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(nlohmann_json)
endif()

add_library(project_options INTERFACE)
target_compile_features(project_options INTERFACE cxx_std_23)
target_compile_options(project_options INTERFACE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>)

add_library(web_support
  src/config/test_config.cpp
  src/webdriver/http_transport.cpp
  src/webdriver/browser_session.cpp
  src/pages/sample_app_page.cpp
  src/pages/table_component.cpp
  src/pages/dynamic_table_page.cpp
  src/pages/ajax_page.cpp)
target_include_directories(web_support PUBLIC src)
target_link_libraries(web_support PUBLIC project_options CURL::libcurl nlohmann_json::nlohmann_json)

add_library(allure_reporting src/reporting/allure_reporter.cpp)
target_link_libraries(allure_reporting PUBLIC web_support GTest::gtest)

add_executable(web_tests
  tests/main.cpp
  tests/support/browser_fixture.cpp
  tests/sample_app_test.cpp
  tests/dynamic_table_test.cpp
  tests/ajax_test.cpp)
target_include_directories(web_tests PRIVATE tests)
target_link_libraries(web_tests PRIVATE web_support allure_reporting GTest::gtest)

include(CTest)
if(BUILD_TESTING)
  add_test(NAME web_scenarios COMMAND web_tests)
  set_tests_properties(web_scenarios PROPERTIES TIMEOUT 240)
endif()
