# Google Drive for mpvx, as a plugin.
#
#   alone:         cmake --preset dev && cmake --build --preset dev -j2 && ctest --preset dev
#   inside mpvx:   cmake --preset dev-debug -DMPVX_PLUGIN_SOURCE=<this folder>    (in mpvx)
#
# Inside mpvx's build it uses mpvx's own SDK, and there are also tests with the real mpvx (tests/host).
cmake_minimum_required(VERSION 3.25)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/mpvx-plugin.json" _manifest)
string(JSON _version GET "${_manifest}" version)
project(mpvx-plugin-gdrive VERSION ${_version} LANGUAGES C CXX)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS mpvx-plugin.json)

option(MPVX_GDRIVE_TESTS "Build the tests" ON)
option(MPVX_GDRIVE_STATIC_RUNTIME "Link the C++ library into the program, for a release" OFF)

if(PROJECT_IS_TOP_LEVEL)
    include(cmake/Standalone.cmake)
endif()
find_package(OpenSSL REQUIRED COMPONENTS Crypto)

# Everything but main(): on Android the plugin is a part of the app.
add_library(mpvx_gdrive STATIC
    src/cloud/accounts.cpp
    src/cloud/drive_api.cpp
    src/cloud/json.cpp
    src/cloud/links.cpp
    src/cloud/listing.cpp
    src/cloud/oauth.cpp
    src/cloud/token_provider.cpp
    src/cloud/transfer_queue.cpp
    src/cloud/ytdlp.cpp
    src/gdrive/account_service.cpp
    src/gdrive/library.cpp
    src/gdrive/page.cpp
    src/gdrive/plugin.cpp
    src/gdrive/saving.cpp
    src/gdrive/settings.cpp
    src/gdrive/streams.cpp
)
target_include_directories(mpvx_gdrive PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(mpvx_gdrive PUBLIC mpvx::plugin_sdk PRIVATE OpenSSL::Crypto mpvx_warnings mpvx_hardening)
set_target_properties(mpvx_gdrive PROPERTIES POSITION_INDEPENDENT_CODE ON)

# The package is put together in <build folder>/package, for `mpvx --plugin-dev` and package.sh.
set(MPVX_GDRIVE_PACKAGE "${CMAKE_CURRENT_BINARY_DIR}/package")
add_executable(mpvx-gdrive src/main.cpp)
target_link_libraries(mpvx-gdrive PRIVATE mpvx_gdrive mpvx_warnings mpvx_hardening)
if(MPVX_GDRIVE_STATIC_RUNTIME)
    include(CheckLinkerFlag)
    check_linker_flag(CXX -static-libstdc++ MPVX_GDRIVE_HAS_STATIC_RUNTIME)
    if(NOT MPVX_GDRIVE_HAS_STATIC_RUNTIME)
        unset(MPVX_GDRIVE_HAS_STATIC_RUNTIME CACHE)  # look again next time
        message(FATAL_ERROR "The static C++ library is missing (Fedora: libstdc++-static). "
            "-DMPVX_GDRIVE_STATIC_RUNTIME=OFF builds without it, for this computer only.")
    endif()
    target_link_options(mpvx-gdrive PRIVATE -static-libstdc++ -static-libgcc)
endif()
# Only /usr and the package's folder exist where it runs.
set_target_properties(mpvx-gdrive PROPERTIES SKIP_BUILD_RPATH ON RUNTIME_OUTPUT_DIRECTORY "${MPVX_GDRIVE_PACKAGE}/bin")
configure_file(mpvx-plugin.json "${MPVX_GDRIVE_PACKAGE}/mpvx-plugin.json" COPYONLY)

if(MPVX_GDRIVE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
