cmake_minimum_required(VERSION 3.30)
project(agent LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(SQLite3 REQUIRED)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)

function(add_agent_program name entry)
    add_executable(${name} ${entry} ${SOURCES})
    target_include_directories(${name} PRIVATE src)
    target_link_libraries(${name} PRIVATE CURL::libcurl nlohmann_json::nlohmann_json SQLite::SQLite3 stdc++exp)
endfunction()

add_agent_program(agent src/main.cpp)

file(GLOB TESTS CONFIGURE_DEPENDS tests/test_*.cpp)
foreach(test_file ${TESTS})
    get_filename_component(test_name ${test_file} NAME_WE)
    add_agent_program(${test_name} ${test_file})
endforeach()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/benchmark/run_eval.cpp)
    add_agent_program(run_eval benchmark/run_eval.cpp)
endif()
