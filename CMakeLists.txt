cmake_minimum_required(VERSION 3.21)

project(FlowType
    VERSION 1.0.0
    DESCRIPTION "FlowType cross-platform desktop typing tutor"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Source files hold non-ASCII text (key labels, dashes, ticks): read them as UTF-8, not the system code page, and
    # let <cmath> define M_PI.
    add_compile_options(/utf-8)
    add_compile_definitions(_USE_MATH_DEFINES)
endif()

# Keep a build from taking the whole machine. Each C++ compile of Qt code can use around a gigabyte, and a link
# more, so an unlimited parallel build (plain `ninja`, or `cmake --build . --parallel`) can fill RAM and freeze the
# desktop. With the Ninja generator these pools hold compiles and links to a fixed count whatever -j says. Raise
# FLOWTYPE_BUILD_JOBS (-DFLOWTYPE_BUILD_JOBS=8) on a bigger machine. Makefile builds ignore pools: use the "dev"
# build preset (CMakePresets.json) or pass -j yourself.
set(FLOWTYPE_BUILD_JOBS 3 CACHE STRING "Most compile jobs to run at once (Ninja generator)")
set_property(GLOBAL APPEND PROPERTY JOB_POOLS flowtype_compile=${FLOWTYPE_BUILD_JOBS} flowtype_link=2)
set(CMAKE_JOB_POOL_COMPILE flowtype_compile)
set(CMAKE_JOB_POOL_LINK flowtype_link)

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

# `cpack` (after a build) makes one archive of the installed program: a zip on Windows, a disk image on macOS and a
# tarball on Linux. Nothing here publishes anything.
set(CPACK_PACKAGE_NAME "FlowType")
set(CPACK_PACKAGE_VENDOR "FlowType")
set(CPACK_PACKAGE_FILE_NAME "FlowType-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
if(WIN32)
    set(CPACK_GENERATOR ZIP)
elseif(APPLE)
    set(CPACK_GENERATOR DragNDrop)
else()
    set(CPACK_GENERATOR TGZ)
endif()
include(CPack)
