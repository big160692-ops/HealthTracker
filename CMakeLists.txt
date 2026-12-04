cmake_minimum_required(VERSION 3.16)
project(HealthTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Network)

add_executable(HealthTracker WIN32 ui/main.cpp)
target_link_libraries(HealthTracker PRIVATE Qt6::Widgets Qt6::Network)
target_compile_definitions(HealthTracker PRIVATE
    HEALTH_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
)
