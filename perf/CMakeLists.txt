aux_source_directory(. SRC)
add_executable(sfc-perf-test ${SRC})
target_link_libraries(sfc-perf-test sfc)
target_include_directories(sfc-perf-test PRIVATE ${PROJECT_SOURCE_DIR}/src)
