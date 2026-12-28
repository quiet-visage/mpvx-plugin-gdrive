# The parsers of what comes from outside: Google's and yt-dlp's answers, links and addresses. GCC has no
# libFuzzer, so each target has a driver that repeats the corpus with seeded random changes.
add_library(mpvx_gdrive_fuzz_driver OBJECT fuzz_driver_main.cpp)
target_compile_features(mpvx_gdrive_fuzz_driver PRIVATE cxx_std_26)
target_link_libraries(mpvx_gdrive_fuzz_driver PRIVATE mpvx_warnings)

function(gdrive_fuzz name source corpus iterations)
    set(target mpvx_gdrive_fuzz_${name})
    add_executable(${target} ${source} $<TARGET_OBJECTS:mpvx_gdrive_fuzz_driver>)
    target_link_libraries(${target} PRIVATE mpvx_gdrive mpvx_glaze mpvx_warnings)
    add_test(NAME gdrive_fuzz_${name}
        COMMAND ${target}
            --corpus ${CMAKE_CURRENT_SOURCE_DIR}/corpus/${corpus}
            --regressions ${CMAKE_CURRENT_SOURCE_DIR}/regressions/${corpus}
            --iterations ${iterations} --seed 1 --max-len 4096)
    set_tests_properties(gdrive_fuzz_${name} PROPERTIES TIMEOUT 300)
endfunction()

foreach(entry IN ITEMS
        file_list=FileList about=About change_list=ChangeList token=TokenResponse client_secret=ClientSecretFile
        api_error=ApiError ytdlp_info=ytdlp::InfoDict ytdlp_playlist=ytdlp::Playlist)
    string(REGEX MATCH "^([^=]+)=(.+)$" _ "${entry}")
    set(dto ${CMAKE_MATCH_1})
    set(type ${CMAKE_MATCH_2})
    gdrive_fuzz(json_${dto} fuzz_cloud_json.cpp cloud_json 5000)
    target_compile_definitions(mpvx_gdrive_fuzz_json_${dto} PRIVATE "MPVX_FUZZ_DTO=mpvx::cloud::wire::${type}")
endforeach()
gdrive_fuzz(drive_link fuzz_drive_link.cpp drive_link 100000)
gdrive_fuzz(drive_address fuzz_drive_address.cpp drive_address 100000)
gdrive_fuzz(ytdlp_progress fuzz_ytdlp_progress.cpp ytdlp_progress 100000)
