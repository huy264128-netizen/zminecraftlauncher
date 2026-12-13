cmake_minimum_required(VERSION 3.20)
project(zml_oauth_tests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.9 REQUIRED COMPONENTS Core Gui Network NetworkAuth Test)
enable_testing()
add_library(oauth_test_support STATIC
    ../../src/Account/OAuth.cpp ../../include/Account/OAuth.hpp)
target_include_directories(oauth_test_support PUBLIC ../../include)
target_link_libraries(oauth_test_support PUBLIC Qt6::Core Qt6::Gui Qt6::Network Qt6::NetworkAuth)
add_executable(oauth_test OAuthTest.cpp)
target_link_libraries(oauth_test PRIVATE oauth_test_support Qt6::Test)
add_test(NAME oauth_test COMMAND oauth_test)
set_tests_properties(oauth_test PROPERTIES TIMEOUT 30)

# 仅手动运行，避免 CTest 打开浏览器或访问真实账号。
add_executable(oauth_login EXCLUDE_FROM_ALL OAuthLogin.cpp)
target_link_libraries(oauth_login PRIVATE oauth_test_support)
