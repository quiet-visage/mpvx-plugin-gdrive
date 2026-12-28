# With mpvx's real plugin host, player and library. Only inside mpvx's build.

# Like mpvx-gdrive, but it talks to a server of the test.
add_executable(mpvx-gdrive-test gdrive_test_main.cpp)
target_link_libraries(mpvx-gdrive-test PRIVATE mpvx_gdrive mpvx_glaze mpvx_warnings)
set_target_properties(mpvx-gdrive-test PROPERTIES SKIP_BUILD_RPATH ON)

add_executable(mpvx_gdrive_host_tests test_host.cpp)
target_include_directories(mpvx_gdrive_host_tests PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(mpvx_gdrive_host_tests PRIVATE mpvx_gdrive_fake_google mpvx_plugin mpvx_core Catch2::Catch2WithMain mpvx_warnings)
add_dependencies(mpvx_gdrive_host_tests mpvx-gdrive-test mpvx-plugin-launch)
target_compile_definitions(mpvx_gdrive_host_tests PRIVATE
    MPVX_GDRIVE_DIR="${PROJECT_SOURCE_DIR}"
    MPVX_GDRIVE_TEST_PROGRAM="$<TARGET_FILE:mpvx-gdrive-test>"
    MPVX_PLUGIN_LAUNCH="$<TARGET_FILE:mpvx-plugin-launch>")
# RPATH, not RUNPATH: it also applies to what libmpv loads.
set(_libs "${CMAKE_SOURCE_DIR}/.deps/libmpv/lib")
set_target_properties(mpvx_gdrive_host_tests PROPERTIES BUILD_RPATH "${_libs}")
target_link_options(mpvx_gdrive_host_tests PRIVATE "-Wl,--disable-new-dtags" "-Wl,-rpath-link,${_libs}")
catch_discover_tests(mpvx_gdrive_host_tests PROPERTIES ENVIRONMENT "LD_LIBRARY_PATH=${_libs}:$ENV{LD_LIBRARY_PATH}")
