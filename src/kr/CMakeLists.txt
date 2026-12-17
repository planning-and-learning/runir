add_library(kr SHARED
    arithmetic/outputs/semantics/evaluation_instantiations.cpp
    propositional/outputs/semantics/evaluation_instantiations.cpp
    datalog/outputs/semantics/evaluation_instantiations.cpp
    description_logic/outputs/semantics/evaluation_instantiations.cpp
    indexicals/outputs/semantics/evaluation_instantiations.cpp
    measures/outputs/semantics/evaluation_instantiations.cpp
    relational/outputs/semantics/evaluation_instantiations.cpp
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
    datalog/semantics/incremental/evaluator.cpp
    datalog/syntax/formatter.cpp
    datalog/semantics/goal_search.cpp
    datalog/semantics/plain.cpp
    datalog/semantics/planner.cpp
    datalog/semantics/recursive.cpp
    datalog/syntax/repository.cpp
    indexicals/syntax/repository.cpp
    measures/syntax/repository.cpp
    arithmetic/syntax/repository.cpp
    propositional/syntax/repository.cpp
    propositional/syntax/formatter.cpp
    arithmetic/syntax/formatter.cpp
    measures/syntax/formatter.cpp
    indexicals/syntax/formatter.cpp
    datalog/semantics/strata.cpp
    datalog/semantics/stratification.cpp
    datalog/semantics/translation.cpp
    datalog/semantics/weighted.cpp
    relational/semantics/distance.cpp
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
    relational/syntax/repository.cpp
    domain_context.cpp
    task_context.cpp
    description_logic/syntax/formatter.cpp
    description_logic/syntax/formatter_0.cpp
    description_logic/syntax/formatter_1.cpp
    relational/expression/optimization/optimization.cpp
    relational/expression/optimization/translation.cpp
    relational/expression/syntax/formatter.cpp
    relational/expression/syntax/query_construction.cpp
    relational/expression/syntax/repository.cpp
    relational/expression/syntax/syntactic_complexity.cpp
    description_logic/syntax/repository.cpp
    description_logic/syntax/repository_0.cpp
    description_logic/syntax/repository_1.cpp
    description_logic/semantics/denotation_caches.cpp
    description_logic/semantics/evaluation.cpp
    description_logic/semantics/formatter.cpp
    datalog/outputs/syntax/ast_builder.cpp
    description_logic/semantics/repository.cpp
    description_logic/semantics/state_evaluation_context.cpp
    description_logic/semantics/syntactic_complexity.cpp
    description_logic/syntax/parser/parser.cpp
    description_logic/outputs/syntax/ast_builder.cpp
    features/syntax/parser/parser.cpp
    features/syntax/ast_builder.cpp
    relational/expression/syntax/parser/parser.cpp
    relational/outputs/syntax/ast_builder.cpp
    indexicals/syntax/parser/parser.cpp
    indexicals/outputs/syntax/ast_builder.cpp
    measures/syntax/parser/parser.cpp
    measures/outputs/syntax/ast_builder.cpp
    propositional/syntax/parser/parser.cpp
    propositional/outputs/syntax/ast_builder.cpp
    arithmetic/syntax/parser/parser.cpp
    arithmetic/outputs/syntax/ast_builder.cpp
    policy/analysis/formatter_structural_termination.cpp
    policy/analysis/incomplete_structural_termination.cpp
    policy/analysis/program_structural_termination.cpp
    policy/syntax/module_factory.cpp
    policy/syntax/parser/parser.cpp
    description_logic/outputs/syntax/parser.cpp
    indexicals/outputs/semantics/evaluation.cpp
    features/semantics/values.cpp
    features/syntax/formatter.cpp
    features/syntax/repository.cpp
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
)
add_library(runir::kr ALIAS kr)

set_target_properties(kr PROPERTIES OUTPUT_NAME runir_kr)

# The relational component's sources of each directory listed share most of their instantiations: batched, they compile
# them once (brokkr's template rules, rule 11). The free relations' repository (relational/free_relations.cpp) and the
# Datalog evaluator's sources, at their components' roots, are compiled each on its own, and so is the query repository's
# (relational/syntax/repository.cpp): it sees the definitions of every held part (keyed_impl.hpp), which its batch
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
set_source_files_properties(relational/syntax/repository.cpp PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # GCC 15 reports the value-initialized element Boost.Spirit X3 parses a list's items into as maybe uninitialized.
    set_source_files_properties(classifier/syntax/parser/parser.cpp PROPERTIES COMPILE_OPTIONS -Wno-maybe-uninitialized)
endif()

target_compile_features(kr PUBLIC cxx_std_20)

target_compile_definitions(kr
    PUBLIC
        # The AST variants have up to 30 alternatives.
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
