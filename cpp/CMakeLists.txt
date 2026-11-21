cmake_minimum_required(VERSION 3.16)

project(BlockFlix)

set(CMAKE_CXX_STANDARD 17)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(BlockFlix main.cpp)

target_link_libraries(BlockFlix PRIVATE Qt6::Widgets)

find_program(WINDEPLOYQT_EXECUTABLE windeployqt
    HINTS "${Qt6_DIR}/../../../bin" "C:/Qt/6.12.0/mingw_64/bin")
if(NOT WINDEPLOYQT_EXECUTABLE)
    message(WARNING "windeployqt not found - 'run' will fail to deploy Qt DLLs")
endif()

# "run" task: builds BlockFlix if needed, then launches it
add_custom_target(run
    COMMAND ${WINDEPLOYQT_EXECUTABLE} $<TARGET_FILE:BlockFlix>
    COMMAND $<TARGET_FILE:BlockFlix>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:BlockFlix>
    USES_TERMINAL
)
add_dependencies(run BlockFlix)


# 21/11/26, movies.csv now copies the dataset next to the exe upon build
add_custom_command(TARGET BlockFlix POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/tmdb_dataset/movies.csv
            $<TARGET_FILE_DIR:BlockFlix>
)