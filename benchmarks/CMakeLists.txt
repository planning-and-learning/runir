# The relational component's benchmarks (runir::kr::relational).
find_package(benchmark 1.8.3 REQUIRED PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)
find_package(Threads REQUIRED)

foreach(benchmark incremental distance query)
    add_executable(relational_${benchmark}_benchmark "kr/relational/semantics/${benchmark}.cpp" "${PROJECT_SOURCE_DIR}/tests/unit/kr/relational/query_helpers.cpp")
    target_link_libraries(relational_${benchmark}_benchmark PRIVATE runir::kr benchmark::benchmark_main Threads::Threads)
endforeach()
