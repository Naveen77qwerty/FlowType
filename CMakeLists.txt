cmake_minimum_required(VERSION 3.21)

project(FlowType
    VERSION 0.1.0
    DESCRIPTION "FlowType cross-platform desktop typing tutor"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 QUIET COMPONENTS Widgets Svg)
if(NOT Qt6_FOUND)
    message(FATAL_ERROR
        "Qt6 (Widgets and Svg components) was not found.\n"
        "Install Qt 6 development packages for your platform, or set CMAKE_PREFIX_PATH "
        "to your Qt 6 installation directory, for example:\n"
        "  cmake -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/gcc_64"
    )
endif()

qt_standard_project_setup()

enable_testing()

add_subdirectory(cpp)
add_subdirectory(tests)
