cmake_minimum_required(VERSION 3.20)
project(pool)

add_executable(pool
    src/main.cpp

    src/area.cpp
    src/ball.cpp
    src/button.cpp
    src/font.cpp
    src/math.cpp
    src/physics.cpp
    src/renderwindow.cpp
    src/texturemanager.cpp
)

target_include_directories(pool PRIVATE
    ${CMAKE_SOURCE_DIR}/src/include
)

find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)
find_package(SDL3_ttf CONFIG REQUIRED)
find_package(SDL3_mixer CONFIG REQUIRED)


target_link_libraries(pool PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_ttf::SDL3_ttf
    SDL3_mixer::SDL3_mixer
)

if(MINGW)
    target_link_libraries(pool PRIVATE
        -static
    )
endif()