cmake_minimum_required(VERSION 3.16)
project(LR2CPP CXX)

# Заголовки в headers/, реализации в src/, точка входа в main.cpp
file(GLOB SRC_FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

add_executable(dbms
    main.cpp
    ${SRC_FILES}
)

target_include_directories(dbms PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/headers)
set_target_properties(dbms PROPERTIES CXX_STANDARD 17 CXX_EXTENSIONS OFF)
target_compile_options(dbms PRIVATE -Wall -Wextra)
