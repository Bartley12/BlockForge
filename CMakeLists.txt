cmake_minimum_required(VERSION 3.15)
project(BlockForgeStarter)

set(CMAKE_CXX_STANDARD 17)

# Vcpkg integration
set(CMAKE_TOOLCHAIN_FILE "C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")

# Required packages
find_package(raylib CONFIG REQUIRED)
find_package(Bullet CONFIG REQUIRED)

# Your source files
add_executable(BlockForgeStarter
    main.cpp
    game.cpp
)

# Link Raylib and Bullet
target_link_libraries(BlockForgeStarter PRIVATE raylib Bullet::BulletDynamics Bullet::BulletCollision Bullet::LinearMath)
