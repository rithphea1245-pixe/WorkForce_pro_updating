cmake_minimum_required(VERSION 3.20)

project(WorkerManagementSystem
    VERSION 2.0.0
    DESCRIPTION "Professional C++ Worker Management System with OOP, XLSX storage, tabulate UI, colors, emojis, and centered terminal dashboards"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Put exe in build/bin for all generators/configurations.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
foreach(CONFIG_TYPE Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER ${CONFIG_TYPE} CONFIG_TYPE_UPPER)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CONFIG_TYPE_UPPER} ${CMAKE_BINARY_DIR}/bin)
endforeach()

include(FetchContent)

# -----------------------------
# Dependency: tabulate
# -----------------------------
set(TABULATE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    tabulate
    GIT_REPOSITORY https://github.com/p-ranav/tabulate.git
    GIT_TAG        v1.5
)
FetchContent_MakeAvailable(tabulate)

if(TARGET tabulate::tabulate)
    set(TABULATE_TARGET tabulate::tabulate)
elseif(TARGET tabulate)
    set(TABULATE_TARGET tabulate)
else()
    message(FATAL_ERROR "tabulate target was not found after FetchContent_MakeAvailable(tabulate)")
endif()

# -----------------------------
# Dependency: xlnt
# First try installed package, then fetch from GitHub.
# -----------------------------
find_package(xlnt CONFIG QUIET)

if(NOT xlnt_FOUND)
    message(STATUS "xlnt package was not found. Fetching xlnt from GitHub...")
    set(TESTS OFF CACHE BOOL "" FORCE)
    set(SAMPLES OFF CACHE BOOL "" FORCE)
    set(BENCHMARKS OFF CACHE BOOL "" FORCE)
    set(STATIC ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        xlnt
        GIT_REPOSITORY https://github.com/tfussell/xlnt.git
        GIT_TAG        master
    )
    FetchContent_MakeAvailable(xlnt)
endif()

if(TARGET xlnt::xlnt)
    set(XLNT_TARGET xlnt::xlnt)
elseif(TARGET xlnt)
    set(XLNT_TARGET xlnt)
else()
    message(FATAL_ERROR "xlnt target was not found. Install xlnt or check internet connection for FetchContent.")
endif()

# -----------------------------
# Source files
# -----------------------------
set(PROJECT_HEADERS
    include/Models.hpp
    include/Utils.hpp
    include/ExcelDatabase.hpp
    include/WorkerService.hpp
    include/AuthService.hpp
    include/Menu.hpp
)

set(PROJECT_SOURCES
    src/main.cpp
    src/Utils.cpp
    src/ExcelDatabase.cpp
    src/WorkerService.cpp
    src/AuthService.cpp
    src/Menu.cpp
)

add_executable(worker_management
    ${PROJECT_HEADERS}
    ${PROJECT_SOURCES}
)

target_include_directories(worker_management PRIVATE include)

target_link_libraries(worker_management PRIVATE
    ${XLNT_TARGET}
    ${TABULATE_TARGET}
)

target_compile_definitions(worker_management PRIVATE
    PROJECT_ROOT="${CMAKE_SOURCE_DIR}"
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

if(MSVC)
    target_compile_options(worker_management PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(worker_management PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy the data folder beside the executable after build.
add_custom_command(TARGET worker_management POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:worker_management>/data"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:worker_management>/data"
)
