add_library(kr SHARED
    datalog/free_relations.cpp
    datalog/optimization/details/cost.cpp
    datalog/optimization/details/estimation.cpp
    datalog/optimization/details/join_block.cpp
    datalog/optimization/details/normalization.cpp
    datalog/optimization/details/optimization.cpp
    datalog/optimization/details/structural.cpp
    datalog/semantics/bound/query_evaluation.cpp
    datalog/semantics/bound/union_normal_form.cpp
    datalog/aggregate.cpp
    datalog/construction.cpp
    datalog/evaluator.cpp
    datalog/formatter.cpp
    datalog/goal_search.cpp
    datalog/plain.cpp
    datalog/planner.cpp
    datalog/recursive.cpp
    datalog/repository.cpp
    datalog/strata.cpp
    datalog/stratification.cpp
    datalog/translation.cpp
    datalog/weighted.cpp
    datalog/semantics/details/distance.cpp
    datalog/semantics/details/min_distance.cpp
    datalog/semantics/details/plans.cpp
    datalog/semantics/generic_join.cpp
    datalog/semantics/incremental/delta.cpp
    datalog/semantics/incremental/details/distance_repair.cpp
    datalog/semantics/incremental/distance.cpp
    datalog/semantics/incremental/join.cpp
    datalog/semantics/incremental/projection.cpp
    datalog/semantics/query_evaluation.cpp
    datalog/syntax/copy.cpp
    datalog/syntax/formatter.cpp
    datalog/syntax/operator_builder.cpp
    datalog/syntax/query.cpp
    datalog/syntax/query_construction.cpp
    datalog/syntax/query_repository.cpp
    domain_context.cpp
    task_context.cpp
    dl/formatter.cpp
    dl/formatter_0.cpp
    dl/formatter_1.cpp
    dl/optimization.cpp
    dl/query_construction.cpp
    dl/repository.cpp
    dl/repository_0.cpp
    dl/repository_1.cpp
    dl/repository_2.cpp
    dl/repository_3.cpp
    dl/translations/ygg_query.cpp
    dl/semantics/denotation_caches.cpp
    dl/semantics/evaluation.cpp
    dl/semantics/formatter.cpp
    dl/semantics/heuristics/projection.cpp
    parser/datalog.cpp
    dl/semantics/repository.cpp
    dl/semantics/state_evaluation_context.cpp
    dl/semantics/syntactic_complexity.cpp
    dl/cnf_grammar/builder.cpp
    dl/cnf_grammar/constructor_repository.cpp
    dl/cnf_grammar/formatter.cpp
    dl/cnf_grammar/generate_ground.cpp
    dl/cnf_grammar/generate_lifted.cpp
    dl/cnf_grammar/generation_state.cpp
    dl/cnf_grammar/translate.cpp
    dl/grammar/constructor_repository.cpp
    dl/grammar/constructor_repository_0.cpp
    dl/grammar/constructor_repository_1.cpp
    dl/grammar/formatter.cpp
    dl/grammar/base/grammar_factory.cpp
    dl/grammar/base/parser.cpp
    dl/grammar/parser/parser.cpp
    dl/grammar/parser/parser_instantiations.cpp
    policy/dl/formatter.cpp
    policy/dl/incomplete_structural_termination.cpp
    policy/dl/program_structural_termination.cpp
    policy/dl/module_factory.cpp
    policy/dl/parser/parser.cpp
    policy/dl/parser/parser_instantiations.cpp
    policy/dl/parser.cpp
    policy/dl/structural_termination.cpp
    policy/dl/structural_termination/analysis.cpp
    policy/dl/structural_termination/incomplete_result.cpp
    policy/dl/structural_termination/result.cpp
    policy/formatter.cpp
    policy/program_executor_ground.cpp
    policy/program_executor_lifted.cpp
    policy/formatter_feature.cpp
    policy/formatter_0.cpp
    policy/formatter_1.cpp
    policy/formatter_execution.cpp
    policy/repository.cpp
    policy/repository_0.cpp
    policy/repository_1.cpp
    policy/structural_termination.cpp
    policy/structural_termination/incomplete.cpp
    policy/structural_termination/policy_graph.cpp
    policy/structural_termination/scc_refinement_forest.cpp
    policy/structural_termination/sieve.cpp
    uns/dl/classifier_factory.cpp
    uns/dl/parser.cpp
    uns/dl/parser/parser.cpp
    uns/formatter.cpp
    uns/dl/parser/parser_instantiations.cpp
)
add_library(runir::kr ALIAS kr)

set_target_properties(kr PROPERTIES OUTPUT_NAME runir_kr)

# The datalog component's sources of each directory listed share most of their instantiations: batched, they compile
# them once (brokkr's template rules, rule 11). The Datalog evaluator's sources and the free relations' repository
# (datalog/free_relations.cpp), at the component's root, are compiled each on its own, and so is the query repository's
# (datalog/syntax/query_repository.cpp): it sees the definitions of every held part (keyed_impl.hpp), which its batch
# would then instantiate implicitly for the free relations' repository too.
brokkr_unity_directories(
    kr
    ENABLED ${RUNIR_UNITY_BUILD}
    DIRECTORIES
        datalog/optimization/details
        datalog/semantics
        datalog/semantics/bound
        datalog/semantics/details
        datalog/semantics/incremental
        datalog/syntax
)
set_source_files_properties(datalog/syntax/query_repository.cpp PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # GCC 15 reports the value-initialized element Boost.Spirit X3 parses a list's items into as maybe uninitialized.
    set_source_files_properties(uns/dl/parser/parser_instantiations.cpp PROPERTIES COMPILE_OPTIONS -Wno-maybe-uninitialized)
    # GCC 13's IPA mod/ref pass crashes (segmentation fault) on the builder instantiations of the grammar repositories
    # (the recursion of yggdrasil's insert_child/find_child over their many record kinds), and so does its LTO streamer
    # once the pass is off for them alone: compiled without both.
    set_source_files_properties(dl/grammar/constructor_repository_0.cpp dl/grammar/constructor_repository_1.cpp dl/cnf_grammar/builder.cpp PROPERTIES COMPILE_OPTIONS "-fno-ipa-modref;-fno-lto")
endif()

target_compile_features(kr PUBLIC cxx_std_20)

target_compile_definitions(kr
    PUBLIC
        # The DL grammar AST variants have up to 30 alternatives (include/runir/kr/dl/grammar/ast/ast.hpp).
        # The MPL list limit comes from tyr and loki (50); every translation unit must agree on it.
        BOOST_VARIANT_LIMIT_TYPES=30
)

target_include_directories(kr
    PRIVATE
        ${PROJECT_SOURCE_DIR}/src
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(kr
    PUBLIC
        yggdrasil::yggdrasil
        fmt::fmt
        runir::datasets
        tyr::core
)

if(APPLE)
    set(RUNIR_KR_LIBRARY_ORIGIN "@loader_path")
elseif(UNIX)
    set(RUNIR_KR_LIBRARY_ORIGIN "$ORIGIN")
endif()

set_target_properties(kr PROPERTIES INSTALL_RPATH "${RUNIR_KR_LIBRARY_ORIGIN}")

install(
    TARGETS kr
    EXPORT runirTargets
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT runir
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}" COMPONENT runir
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT runir
    INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
