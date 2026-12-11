cmake_minimum_required(VERSION 3.16)

project(BlockFlix)

set(CMAKE_CXX_STANDARD 17)

# Release builds use -O2 (CMake's GCC default would be -O3).
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")

# Single-config generators (MinGW Makefiles) ignore "--config Debug",
# so default to a Debug build when none is chosen. This adds -g for GDB.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

if(WIN32)
    file(GLOB _qt_candidates "C:/Qt/6.*/mingw_64")
    list(APPEND CMAKE_PREFIX_PATH ${_qt_candidates} "$ENV{QTDIR}")
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(BlockFlix main.cpp crud.cpp)

target_link_libraries(BlockFlix PRIVATE Qt6::Widgets)

# Close a running BlockFlix.exe before linking, otherwise Windows locks the
# file and the build fails with "Permission denied". Always exits 0, so the
# build carries on when BlockFlix isn't running.
if(WIN32)
    # add_custom_command(TARGET BlockFlix PRE_LINK
    #     COMMAND powershell -NoProfile -Command "Stop-Process -Name BlockFlix -Force -ErrorAction SilentlyContinue; exit 0"
    #     VERBATIM
    # )
endif()

# Makes out-of-range vector/string access abort with a readable message
target_compile_definitions(BlockFlix PRIVATE
    $<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS>
)

# Copy Qt DLLs and plugins next to the exe so it can launch
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt
        HINTS "${Qt6_DIR}/../../../bin"
    )
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET BlockFlix POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations "$<TARGET_FILE:BlockFlix>"
        )
    else()
        message(WARNING "windeployqt not found - BlockFlix.exe may fail to start")
    endif()
endif()

# "run" task: builds BlockFlix if needed, then launches it
add_custom_target(run
    COMMAND $<TARGET_FILE:BlockFlix>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:BlockFlix>
    USES_TERMINAL
)
add_dependencies(run BlockFlix)

# 21/11/26, movies.csv now copies the dataset next to the exe upon build
add_custom_command(TARGET BlockFlix POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/tmdb_dataset/movies_10k.csv
            ${CMAKE_CURRENT_SOURCE_DIR}/tmdb_dataset/movies_70k.csv
            ${CMAKE_CURRENT_SOURCE_DIR}/tmdb_dataset/movies_500k_dups.csv
            ${CMAKE_CURRENT_SOURCE_DIR}/tmdb_dataset/movies_1000k_dups.csv
            $<TARGET_FILE_DIR:BlockFlix>
)