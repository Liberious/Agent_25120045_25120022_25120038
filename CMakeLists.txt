cmake_minimum_required(VERSION 3.30)
project(agent LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(SQLite3 REQUIRED)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(agent ${SOURCES})
target_include_directories(agent PRIVATE src)
target_link_libraries(agent PRIVATE CURL::libcurl nlohmann_json::nlohmann_json SQLite::SQLite3 stdc++exp)
