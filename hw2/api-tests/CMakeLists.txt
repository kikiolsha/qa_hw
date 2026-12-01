cmake_minimum_required(VERSION 3.25)
project(pizza_api_tests VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CheckCXXSourceCompiles)
check_cxx_source_compiles("
  #include <expected>
  #include <format>
  int main() {
  auto value = std::expected<int, int>{1}.transform([](int n) { return n + 1; });
  return std::format(\"{}\", *value).empty();
  }" HAS_REQUIRED_CXX23)
if(NOT HAS_REQUIRED_CXX23)
  message(FATAL_ERROR "A C++23 standard library with std::expected monadic operations and std::format is required (e.g. GCC 14+).")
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

add_library(api_support
  src/config/test_config.cpp
  src/http/http_client.cpp
  src/clients/orders_client.cpp
  src/clients/workflow_client.cpp
  src/contracts/response_contracts.cpp)
target_include_directories(api_support PUBLIC src)
target_link_libraries(api_support PUBLIC project_options CURL::libcurl nlohmann_json::nlohmann_json)

add_library(allure_reporting src/reporting/allure_reporter.cpp)
target_link_libraries(allure_reporting PUBLIC api_support GTest::gtest)

add_executable(api_tests
  tests/main.cpp tests/support/api_fixture.cpp tests/data/order_data.cpp
  tests/create_order_test.cpp tests/get_orders_test.cpp tests/change_status_test.cpp
  tests/cancel_order_test.cpp tests/remove_order_test.cpp tests/workflow_test.cpp
  tests/known_defects_test.cpp)
target_include_directories(api_tests PRIVATE tests)
target_link_libraries(api_tests PRIVATE api_support allure_reporting GTest::gtest)

include(CTest)
if(BUILD_TESTING)
  add_executable(support_tests tests/unit/support_test.cpp tests/data/order_data.cpp)
  target_include_directories(support_tests PRIVATE tests)
  target_link_libraries(support_tests PRIVATE api_support GTest::gtest_main)
  add_test(NAME support_unit COMMAND support_tests)
  set_tests_properties(support_unit PROPERTIES LABELS unit TIMEOUT 30)
  add_test(NAME api_contract COMMAND api_tests --gtest_filter=-KnownDefects.*)
  set_tests_properties(api_contract PROPERTIES LABELS contract TIMEOUT 300)
  add_test(NAME known_defects COMMAND api_tests --gtest_filter=KnownDefects.*)
  set_tests_properties(known_defects PROPERTIES LABELS known-defect TIMEOUT 60)
endif()
