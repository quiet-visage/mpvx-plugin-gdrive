# What mpvx's build provides, for a build without it: the plugin SDK, glaze, Catch2, and the flags.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
include("${CMAKE_CURRENT_LIST_DIR}/CPM.cmake")

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
    message(FATAL_ERROR "This needs GCC 16 or newer, for C++26 reflection")
endif()
set(MPVX_REFLECTION_FLAG_LIST -freflection)

add_library(mpvx_warnings INTERFACE)
target_compile_options(mpvx_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wnon-virtual-dtor -Wcast-align -Wunused -Woverloaded-virtual -Wnull-dereference
    -Wformat=2 -Wshadow -Wswitch-enum -Wundef -Wdouble-promotion -Wcast-qual -Wconversion -Wsign-conversion
    -Wold-style-cast -Wimplicit-fallthrough=3 -Wfloat-equal -Wsuggest-override -Wduplicated-cond
    -Wduplicated-branches -Wlogical-op -Wnrvo)
option(MPVX_WARNINGS_AS_ERRORS "Warnings are errors" OFF)
if(MPVX_WARNINGS_AS_ERRORS)
    target_compile_options(mpvx_warnings INTERFACE -Werror)
endif()
add_library(mpvx_hardening INTERFACE)
target_compile_options(mpvx_hardening INTERFACE
    $<$<CONFIG:Debug>:-ftrivial-auto-var-init=pattern> $<$<NOT:$<CONFIG:Debug>>:-ftrivial-auto-var-init=zero>)
target_compile_definitions(mpvx_hardening INTERFACE $<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS>)

CPMAddPackage(NAME glaze GITHUB_REPOSITORY stephenberry/glaze VERSION 9.1.0 DOWNLOAD_ONLY YES)
add_library(mpvx_glaze INTERFACE)
target_include_directories(mpvx_glaze SYSTEM INTERFACE "${glaze_SOURCE_DIR}/include")

# Only the source of mpvx, for its SDK. The preset "dev" takes it from ../mpvx instead.
CPMAddPackage(NAME mpvx GITHUB_REPOSITORY quiet-visage/mpvx GIT_TAG e24ca129e937db8896a08363e06becdfdd9daf46 DOWNLOAD_ONLY YES)
add_subdirectory("${mpvx_SOURCE_DIR}/sdk/cpp" sdk)

if(MPVX_GDRIVE_TESTS)
    CPMAddPackage(NAME Catch2 GITHUB_REPOSITORY catchorg/Catch2 VERSION 3.7.1 SYSTEM YES)
endif()
