cmake_minimum_required(VERSION 3.16)
project(RopePhysicsLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Статическая сборка SFML, чтобы не копировать DLL вручную
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

include(FetchContent)
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.2
    GIT_SHALLOW ON
)
FetchContent_MakeAvailable(SFML)

add_executable(RopePhysicsLab
    src/main.cpp
    src/physics.cpp
)

if(MSVC)
    # Кодировка UTF-8 для корректного отображения кириллицы в Visual Studio
    target_compile_options(RopePhysicsLab PRIVATE /utf-8)
endif()

target_link_libraries(RopePhysicsLab PRIVATE sfml-graphics)
target_compile_features(RopePhysicsLab PRIVATE cxx_std_17)

# Автоматически копируем папку assets (спрайты) рядом с собранным .exe
add_custom_command(TARGET RopePhysicsLab POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:RopePhysicsLab>/assets
)
