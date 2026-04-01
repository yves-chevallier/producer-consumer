cmake_minimum_required(VERSION 3.16)
project(producteur_consommateur CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 2.5 REQUIRED COMPONENTS graphics window system)

add_executable(prod_cons src/main.cpp)
target_include_directories(prod_cons PRIVATE src)
target_compile_definitions(prod_cons PRIVATE
    ASSETS_PATH="${CMAKE_SOURCE_DIR}/assets/"
    MAPS_PATH="${CMAKE_SOURCE_DIR}/src/world/")
target_link_libraries(prod_cons PRIVATE sfml-graphics sfml-window sfml-system)

if(UNIX)
    target_link_libraries(prod_cons PRIVATE pthread)
endif()
