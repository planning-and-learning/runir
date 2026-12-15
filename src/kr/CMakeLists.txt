add_library(kr SHARED
    relational/free_relations.cpp
    relational/optimization/cost.cpp
    relational/optimization/estimation.cpp
    relational/optimization/join_block.cpp
    relational/optimization/normalization.cpp
    relational/optimization/optimization.cpp
    relational/optimization/structural.cpp
    relational/semantics/bound/query_evaluation.cpp
    relational/semantics/bound/union_normal_form.cpp
    datalog/semantics/aggregate.cpp
    datalog/syntax/construction.cpp
    datalog/semantics/evaluator.cpp
    datalog/syntax/formatter.cpp
    datalog/semantics/goal_search.cpp
    datalog/semantics/plain.cpp
    datalog/semantics/planner.cpp
    datalog/semantics/recursive.cpp
    datalog/syntax/repository.cpp
    datalog/semantics/strata.cpp
    datalog/semantics/stratification.cpp
    datalog/semantics/translation.cpp
    datalog/semantics/weighted.cpp
    relational/semantics/distance.cpp
    relational/semantics/min_distance.cpp
    relational/semantics/plans.cpp
    relational/semantics/generic_join.cpp
    relational/semantics/incremental/delta.cpp
    relational/semantics/incremental/distance_repair.cpp
    relational/semantics/incremental/distance.cpp
    relational/semantics/incremental/join.cpp
    relational/semantics/incremental/projection.cpp
    relational/semantics/query_evaluation.cpp
    relational/syntax/copy.cpp
    relational/syntax/formatter.cpp
    relational/syntax/operator_builder.cpp
    relational/syntax/query.cpp
    relational/syntax/query_construction.cpp
    relational/syntax/query_repository.cpp
    domain_context.cpp
    task_context.cpp
    dl/syntax/formatter.cpp
    dl/syntax/formatter_0.cpp
    dl/syntax/formatter_1.cpp
    dl/optimization/optimization.cpp
    dl/syntax/query_construction.cpp
    dl/syntax/repository.cpp
    dl/syntax/repository_0.cpp
    dl/syntax/repository_1.cpp
    dl/syntax/repository_2.cpp
    dl/syntax/repository_3.cpp
    dl/translations/ygg_query.cpp
    dl/semantics/denotation_caches.cpp
    dl/semantics/evaluation.cpp
    dl/semantics/formatter.cpp
    dl/semantics/heuristics/projection.cpp
    parser/datalog.cpp
    dl/semantics/repository.cpp
    dl/semantics/state_evaluation_context.cpp
    dl/semantics/syntactic_complexity.cpp
    dl/syntax/cnf_grammar/builder.cpp
    dl/syntax/cnf_grammar/constructor_repository.cpp
    dl/syntax/cnf_grammar/formatter.cpp
    dl/syntax/cnf_grammar/generate_ground.cpp
    dl/syntax/cnf_grammar/generate_lifted.cpp
    dl/syntax/cnf_grammar/generation_state.cpp
    dl/syntax/cnf_grammar/translate.cpp
    dl/syntax/grammar/constructor_repository.cpp
    dl/syntax/grammar/constructor_repository_0.cpp
    dl/syntax/grammar/constructor_repository_1.cpp
    dl/syntax/grammar/formatter.cpp
    dl/syntax/grammar/base/grammar_factory.cpp
    dl/syntax/grammar/base/parser.cpp
    dl/syntax/grammar/parser/parser.cpp
    dl/syntax/grammar/parser/parser_instantiations.cpp
    policy/analysis/formatter_structural_termination.cpp
    policy/analysis/incomplete_structural_termination.cpp
    policy/analysis/program_structural_termination.cpp
    policy/syntax/module_factory.cpp
    policy/syntax/parser/parser.cpp
    policy/syntax/parser/parser_instantiations.cpp
    features/dl/syntax/parser.cpp
    features/syntax/formatter.cpp
    policy/syntax/parser.cpp
    policy/analysis/module_structural_termination.cpp
    policy/analysis/structural_termination/analysis.cpp
    policy/analysis/structural_termination/incomplete_result.cpp
    policy/analysis/structural_termination/result.cpp
    policy/syntax/formatter.cpp
    policy/semantics/program_executor_ground.cpp
    policy/semantics/program_executor_lifted.cpp
    policy/syntax/formatter_feature.cpp
    policy/syntax/formatter_0.cpp
    policy/syntax/formatter_1.cpp
    policy/semantics/formatter_execution.cpp
    policy/syntax/repository.cpp
    policy/syntax/repository_0.cpp
    policy/syntax/repository_1.cpp
    policy/analysis/structural_termination.cpp
    policy/analysis/structural_termination/incomplete.cpp
    policy/analysis/structural_termination/policy_graph.cpp
    policy/analysis/structural_termination/scc_refinement_forest.cpp
    policy/analysis/structural_termination/sieve.cpp
    classifier/syntax/classifier_factory.cpp
    classifier/syntax/parser.cpp
    classifier/syntax/parser/parser.cpp
    classifier/syntax/formatter.cpp
    classifier/syntax/parser/parser_instantiations.cpp
)
add_library(runir::kr ALIAS kr)

set_target_properties(kr PROPERTIES OUTPUT_NAME runir_kr)

# The relational component's sources of each directory listed share most of their instantiations: batched, they compile
# them once (brokkr's template rules, rule 11). The free relations' repository (relational/free_relations.cpp) and the
# Datalog evaluator's sources, at their components' roots, are compiled each on its own, and so is the query repository's
# (relational/syntax/query_repository.cpp): it sees the definitions of every held part (keyed_impl.hpp), which its batch
# would then instantiate implicitly for the free relations' repository too.
brokkr_unity_directories(
    kr
    ENABLED ${RUNIR_UNITY_BUILD}
    DIRECTORIES
        relational/optimization
        relational/semantics
        relational/semantics/bound
        relational/semantics/incremental
        relational/syntax
)
set_source_files_properties(relational/syntax/query_repository.cpp PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # GCC 15 reports the value-initialized element Boost.Spirit X3 parses a list's items into as maybe uninitialized.
    set_source_files_properties(classifier/syntax/parser/parser_instantiations.cpp PROPERTIES COMPILE_OPTIONS -Wno-maybe-uninitialized)
    # GCC 13's IPA mod/ref pass crashes (segmentation fault) on the builder instantiations of the grammar repositories
    # (the recursion of yggdrasil's insert_child/find_child over their many record kinds), and so does its LTO streamer
    # once the pass is off for them alone: compiled without both.
    set_source_files_properties(dl/syntax/grammar/constructor_repository_0.cpp dl/syntax/grammar/constructor_repository_1.cpp dl/syntax/cnf_grammar/builder.cpp PROPERTIES COMPILE_OPTIONS "-fno-ipa-modref;-fno-lto")
endif()

target_compile_features(kr PUBLIC cxx_std_20)

target_compile_definitions(kr
    PUBLIC
        # The DL grammar AST variants have up to 30 alternatives (include/runir/kr/dl/syntax/grammar/ast/ast.hpp).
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
