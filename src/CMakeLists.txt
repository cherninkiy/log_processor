add_subdirectory(reader)
add_subdirectory(parser)
add_subdirectory(analyzer)
add_subdirectory(common)

add_executable(log_processor main.cpp)

target_link_libraries(log_processor
    PRIVATE
        reader_lib
        parser_lib
        analyzer_lib
        common_lib
)

# Параллельные алгоритмы STL (step5: std::execution::par) требуют бэкенд TBB
if(TBB_FOUND)
    target_link_libraries(log_processor PRIVATE TBB::tbb)
    target_compile_definitions(log_processor PRIVATE HAVE_TBB)
    message(STATUS "log_processor: TBB enabled (parallel_for_par uses std::execution::par)")
else()
    message(STATUS "log_processor: TBB not found (parallel_for_par falls back to std::thread)")
endif()