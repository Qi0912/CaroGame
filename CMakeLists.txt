cmake_minimum_required(VERSION 3.21)
project(CaroGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Static runtime on MSVC for the Windows portable build.
if(MSVC AND CARO_PORTABLE_WINDOWS)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(WIN32 AND CARO_PORTABLE_WINDOWS)
    set(SFML_STATIC_LIBRARIES ON)
endif()

find_package(SFML 3 REQUIRED COMPONENTS Graphics Audio)

add_executable(caro_game
    src/main.cpp
    src/GameUI.cpp
    src/CaroBoard.cpp
    src/AI_Player.cpp
    src/Heuristic.cpp
)

target_include_directories(caro_game PRIVATE include)
target_link_libraries(caro_game PRIVATE SFML::Graphics SFML::Audio)

# Files are copied, NOT symlinked: safe for portable distribution.
foreach(resource_dir IN ITEMS assets setting save_game)
    if(EXISTS "${CMAKE_SOURCE_DIR}/${resource_dir}")
        add_custom_command(TARGET caro_game POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/${resource_dir}"
                "$<TARGET_FILE_DIR:caro_game>/${resource_dir}"
            VERBATIM
        )
    endif()
endforeach()
