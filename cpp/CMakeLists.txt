cmake_minimum_required(VERSION 3.16)

project(QtTest)

set(CMAKE_CXX_STANDARD 17)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(QtTest main.cpp)

target_link_libraries(QtTest PRIVATE Qt6::Widgets)

# "run" task: builds QtTest if needed, then launches it
add_custom_target(run
    COMMAND $<TARGET_FILE:QtTest>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:QtTest>
    USES_TERMINAL
)
add_dependencies(run QtTest)


# 21/11/26, movies.csv now copies the dataset next to the exe upon build
add_custom_command(TARGET QtTest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/tmdb_dataset/movies.csv
            $<TARGET_FILE_DIR:QtTest>
)