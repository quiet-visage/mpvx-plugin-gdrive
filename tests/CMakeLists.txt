include("${Catch2_SOURCE_DIR}/extras/Catch.cmake")

add_library(mpvx_gdrive_fake_google STATIC fake_google.cpp)
target_include_directories(mpvx_gdrive_fake_google PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(mpvx_gdrive_fake_google PUBLIC mpvx_gdrive mpvx_glaze PRIVATE mpvx_warnings)

add_executable(mpvx_gdrive_tests
    test_gdrive_accounts.cpp
    test_gdrive_json.cpp
    test_gdrive_library.cpp
    test_gdrive_links.cpp
    test_gdrive_listing.cpp
    test_gdrive_oauth.cpp
    test_gdrive_registry.cpp
    test_gdrive_saving.cpp
    test_gdrive_streams.cpp
    test_gdrive_token.cpp
    test_gdrive_transfers.cpp
    test_gdrive_ytdlp.cpp
)
target_link_libraries(mpvx_gdrive_tests PRIVATE mpvx_gdrive_fake_google Catch2::Catch2WithMain mpvx_warnings)
target_compile_definitions(mpvx_gdrive_tests PRIVATE MPVX_GDRIVE_DIR="${PROJECT_SOURCE_DIR}")
catch_discover_tests(mpvx_gdrive_tests)

add_subdirectory(fuzz)
if(TARGET mpvx_plugin)
    add_subdirectory(host)
endif()
