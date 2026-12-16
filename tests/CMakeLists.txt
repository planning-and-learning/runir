find_package(Boost REQUIRED COMPONENTS json PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)
find_package(GTest CONFIG REQUIRED PATHS ${CMAKE_PREFIX_PATH} NO_DEFAULT_PATH)

add_library(runir_test_fixtures STATIC support/fixtures.cpp)
target_include_directories(runir_test_fixtures PUBLIC ${PROJECT_SOURCE_DIR}/tests/unit ${PROJECT_SOURCE_DIR}/tests/support)
target_link_libraries(runir_test_fixtures PRIVATE yggdrasil::yggdrasil Boost::json)
target_compile_definitions(runir_test_fixtures PRIVATE ROOT_DIR="${PROJECT_SOURCE_DIR}")

function(add_runir_test test_name source_file)
    add_executable(${test_name} ${source_file} support/main.cpp)
    target_link_libraries(${test_name}
        PRIVATE
            ${ARGN}
            TBB::tbb
            Boost::json
            GTest::gtest
            runir_test_fixtures
    )
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES FAIL_REGULAR_EXPRESSION "does NOT link in any test case;Running 0 tests")
endfunction()

add_library(runir_test_planning_fixtures STATIC support/planning_fixtures.cpp)
target_include_directories(runir_test_planning_fixtures PUBLIC ${PROJECT_SOURCE_DIR}/tests/unit ${PROJECT_SOURCE_DIR}/tests/support)
target_link_libraries(runir_test_planning_fixtures PRIVATE runir::datasets TBB::tbb runir_test_fixtures)

# The relational component (runir::kr::relational): one test executable per source. The query helpers they share compile
# once.
add_library(runir_test_relational_helpers STATIC unit/kr/relational/query_helpers.cpp)
target_link_libraries(runir_test_relational_helpers PRIVATE runir::kr)

foreach(source IN ITEMS
    syntax/formatter
    syntax/query
    syntax/relaxation
    semantics/allocations
    semantics/distance
    semantics/generic_join
    semantics/incremental
    semantics/operations
    semantics/relation_repository
    semantics/search
    semantics/typed_operations
    optimization/dpccp
    optimization/optimization
    optimization/optimization_estimates
)
    get_filename_component(test ${source} NAME)
    add_runir_test(runir_kr_relational_${test} unit/kr/relational/${source}.cpp runir::kr runir_test_relational_helpers)
endforeach()
# The query optimizer's steps are the library's own headers (src/kr/relational/optimization/), tested directly.
foreach(test IN ITEMS dpccp optimization optimization_estimates)
    target_include_directories(runir_kr_relational_${test} PRIVATE ${PROJECT_SOURCE_DIR}/src)
endforeach()
# Keep allocation replacements isolated from all other test executables.
target_link_libraries(runir_kr_relational_allocations PRIVATE urd::count_allocations)

# The datalog component (runir::kr::datalog).
add_runir_test(runir_kr_datalog_datalog unit/kr/datalog/semantics/datalog.cpp runir::kr)

add_runir_test(runir_datasets_equivalence_graph unit/datasets/equivalence_graph.cpp runir::datasets runir_test_planning_fixtures)
add_runir_test(runir_datasets_state_graph unit/datasets/state_graph.cpp runir::datasets runir_test_planning_fixtures)

set(RUNIR_KR_DESCRIPTION_LOGIC_TYPE_TEST_SOURCES
    unit/kr/description_logic/syntax/constructor.cpp
    unit/kr/description_logic/syntax/constructors.cpp
    unit/kr/description_logic/syntax/family_traits.cpp
    unit/kr/description_logic/semantics/denotation.cpp
    unit/kr/description_logic/syntax/grammar/derivation_rule.cpp
    unit/kr/description_logic/syntax/grammar/grammar.cpp
    unit/kr/description_logic/syntax/grammar/non_terminal.cpp
    unit/kr/description_logic/syntax/cnf_grammar/derivation_rule.cpp
    unit/kr/description_logic/syntax/cnf_grammar/grammar.cpp
    unit/kr/description_logic/syntax/cnf_grammar/non_terminal.cpp
    unit/kr/description_logic/syntax/cnf_grammar/substitution_rule.cpp
)
add_runir_test(runir_kr_description_logic_types "${RUNIR_KR_DESCRIPTION_LOGIC_TYPE_TEST_SOURCES}" runir::kr)
# Type tests of one directory include the same headers and check their types against them: batched, the headers and
# the types are compiled once (rule 11). Each file has its own namespace, runir::tests::<path>, so that its local names
# do not meet another file's. unit/kr/description_logic exceeds the heaviest translation unit merged.
brokkr_unity_directories(runir_kr_description_logic_types ENABLED ${RUNIR_UNITY_BUILD} DIRECTORIES unit/kr/description_logic/syntax/grammar unit/kr/description_logic/syntax/cnf_grammar)
add_runir_test(runir_kr_description_logic_incremental_set_operations unit/kr/description_logic/semantics/incremental_set_operations.cpp runir::kr)

set(RUNIR_KR_POLICY_TYPE_TEST_SOURCES
    unit/kr/policy/semantics/evaluation_context.cpp
    unit/kr/policy/semantics/execution.cpp
    unit/kr/policy/syntax/memory_state.cpp
    unit/kr/policy/syntax/module.cpp
    unit/kr/policy/syntax/program.cpp
    unit/kr/policy/syntax/module_symbol.cpp
    unit/kr/policy/syntax/rule.cpp
    unit/kr/policy/syntax/rule_variant.cpp
    unit/kr/policy/syntax/condition.cpp
    unit/kr/policy/syntax/effect.cpp
    unit/kr/features/syntax/feature.cpp
    unit/kr/description_logic/adaptors/syntax/feature.cpp
    unit/kr/indexicals/syntax/argument.cpp
    unit/kr/indexicals/syntax/register.cpp
)
add_library(runir_kr_policy_types OBJECT ${RUNIR_KR_POLICY_TYPE_TEST_SOURCES})
target_link_libraries(runir_kr_policy_types PRIVATE runir::kr)
brokkr_unity_directories(
    runir_kr_policy_types
    ENABLED ${RUNIR_UNITY_BUILD}
    DIRECTORIES unit/kr/policy/syntax unit/kr/policy/semantics
)

add_runir_test(runir_kr_policy_abstract_structural_termination unit/kr/policy/analysis/structural_termination.cpp runir::kr)
target_include_directories(runir_kr_policy_abstract_structural_termination PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_runir_test(runir_kr_policy_public_structural_termination unit/kr/policy/analysis/public_structural_termination.cpp runir::kr)
add_runir_test(runir_kr_description_logic_adaptors_parser unit/kr/description_logic/adaptors/syntax/parser.cpp runir::kr)
add_runir_test(runir_kr_parser_diagnostics unit/kr/parser_diagnostics.cpp runir::kr)
add_runir_test(
    runir_kr_policy_program_executor
    "unit/kr/policy/module_fixtures.cpp;unit/kr/policy/semantics/datalog_policies.cpp;unit/kr/policy/semantics/program_executor.cpp;unit/kr/policy/syntax/program_parser.cpp;unit/kr/policy/semantics/execution_repository.cpp;unit/kr/policy/semantics/successor_expander.cpp;unit/kr/policy/semantics/successor_expander_lifted.cpp"
    runir::datasets
    runir::kr
    runir_test_planning_fixtures
)
add_runir_test(
    runir_kr_policy_incomplete_structural_termination
    unit/kr/policy/analysis/incomplete_structural_termination.cpp
    runir::datasets
    runir::kr
)
add_runir_test(
    runir_kr_policy_structural_termination
    unit/kr/policy/analysis/module_structural_termination.cpp
    runir::datasets
    runir::kr
)
add_runir_test(runir_kr_grammar_factory unit/kr/description_logic/syntax/grammar/grammar_factory.cpp runir::kr)
add_runir_test(
    runir_kr_description_logic_operators
    "unit/kr/description_logic/syntax/operator_constructors.cpp;unit/kr/description_logic/syntax/operator_parser.cpp"
    runir::datasets
    runir::kr
    runir_test_planning_fixtures
)
brokkr_unity_directories(runir_kr_description_logic_operators ENABLED ${RUNIR_UNITY_BUILD} DIRECTORIES unit/kr/description_logic/syntax)
add_runir_test(runir_kr_classifier_classifier
    unit/kr/classifier/syntax/classifier.cpp
    runir::datasets
    runir::kr
    runir_test_planning_fixtures
)

add_runir_test(runir_kr_description_logic_datalog unit/kr/description_logic/semantics/datalog.cpp runir::kr runir_test_planning_fixtures)
add_runir_test(runir_kr_description_logic_evaluation_storage unit/kr/description_logic/semantics/evaluation_storage.cpp runir::kr runir::datasets runir_test_planning_fixtures)

# Keep allocation replacements isolated from all other test executables.
add_runir_test(runir_kr_description_logic_query_allocations unit/kr/description_logic/semantics/query_allocations.cpp runir::kr runir::datasets runir_test_planning_fixtures
               urd::count_allocations)
