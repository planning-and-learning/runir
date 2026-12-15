// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "record_copy.hpp"

#include <cstdint>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <ranges>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/syntax/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/policy/analysis/incomplete_structural_termination.hpp>
#include <runir/kr/policy/syntax/module_factory.hpp>
#include <runir/kr/policy/syntax/parser.hpp>
#include <runir/kr/policy/analysis/structural_termination.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/syntax/rule_view.hpp>
#include <runir/kr/policy/syntax/memory_state_data.hpp>
#include <stdexcept>
#include <string>
#include <tyr/formalism/planning/parser.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/std_set.hpp>
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vefr/algorithms.hpp>
#include <yggdrasil/serialization/json.hpp>

namespace runir::tests
{

TEST(RunirTests, PolicyStructuralTerminationEmptyModuleIsTerminating)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::ModuleFactory::create_empty(*repository);

    const auto result = kr::policy::structural_termination(module_);
    const auto without_incomplete = kr::policy::structural_termination(module_, kr::policy::default_max_features, false);

    EXPECT_TRUE(result.is_terminating());
    EXPECT_FALSE(result.sieve_result.has_value());
    ASSERT_TRUE(without_incomplete.sieve_result.has_value());
    EXPECT_EQ(without_incomplete.sieve_result.value().counterexample, nullptr);
    EXPECT_TRUE(without_incomplete.sieve_result.value().scc_results.empty());
    EXPECT_TRUE(without_incomplete.sieve_result.value().surviving_rules.empty());
}

TEST(RunirTests, PolicyStructuralTerminationBacktrackHasNoEdgesAndDoesNotPruneOtherRules)
{
    const auto domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    for (const auto cycle : { false, true })
    {
        SCOPED_TRACE(cycle);
        const auto source = fmt::format(R"(
(:module (:symbol worker) (:arguments) (:registers) (:entry m0) (:memory m0) (:features)
  (:rules
    (:rule (:symbol reject)
      (:expression (:source-memory m0) (:backtrack (:conditions))))
    {}
  )
))",
                                        cycle ? R"((:rule (:symbol loop)
      (:expression (:source-memory m0) (:target-memory m0) (:control (:conditions)))))" :
                                                "");
        const auto module_ = kr::policy::parse_module(source, domain.domain(), *repository);
        const auto incomplete = kr::policy::incomplete_structural_termination(module_);
        EXPECT_EQ(incomplete.is_terminating(), !cycle);
        ASSERT_EQ(incomplete.surviving_rules.size(), cycle ? 1 : 0);
        if (cycle)
        {
            EXPECT_EQ(incomplete.surviving_rules.front().rule.symbol(), "loop");
        }
        for (const auto preprocessing : { false, true })
        {
            SCOPED_TRACE(preprocessing);
            const auto result = kr::policy::structural_termination(module_, kr::policy::default_max_features, preprocessing);
            EXPECT_EQ(result.is_terminating(), !cycle);
            if (!preprocessing || cycle)
            {
                ASSERT_TRUE(result.sieve_result.has_value());
                const auto& sieve = *result.sieve_result;
                ASSERT_EQ(sieve.surviving_rules.size(), cycle ? 1 : 0);
                if (cycle)
                {
                    EXPECT_EQ(sieve.surviving_rules.front().symbol(), "loop");
                    ASSERT_NE(sieve.counterexample, nullptr);
                    ASSERT_EQ(sieve.counterexample->num_edges(), 1);
                    EXPECT_EQ(sieve.counterexample->edge_value(0).symbol(), "loop");
                }
                else
                {
                    EXPECT_EQ(sieve.counterexample, nullptr);
                    EXPECT_TRUE(sieve.scc_results.empty());
                }
            }
        }
    }
}

TEST(RunirTests, PolicyStructuralTerminationControlKeepsFeaturesAndPolicyWithoutEffectsChangesThem)
{
    const auto domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // A cycle that decreases n, closed by a return: a Control return keeps n (terminating), a Policy return without
    // effects may increase it (not terminating).
    for (const auto control : { true, false })
    {
        SCOPED_TRACE(control);
        const auto source = fmt::format(R"(
(:module (:symbol worker) (:arguments) (:registers) (:entry m0) (:memory m0 m1)
  (:features (:numerical (:symbol n) (:expression (n_count (c_atomic_state "ball")))))
  (:rules
    (:rule (:symbol decrease)
      (:expression (:source-memory m0) (:target-memory m1) (:policy (:conditions (greater_zero n)) (:effects (decreases n)))))
    (:rule (:symbol back)
      (:expression (:source-memory m1) (:target-memory m0) {}))
  )
))",
                                        control ? "(:control (:conditions))" : "(:policy (:conditions) (:effects))");
        const auto module_ = kr::policy::parse_module(source, domain.domain(), *repository);
        for (const auto preprocessing : { false, true })
        {
            SCOPED_TRACE(preprocessing);
            EXPECT_EQ(kr::policy::structural_termination(module_, kr::policy::default_max_features, preprocessing).is_terminating(), control);
        }
    }
}

TEST(RunirTests, PolicyStructuralTerminationThrowsForIndexicalRules)
{
    const auto domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // Histories (a :reset-spo section) and concept rules have no termination analysis: such programs run with
    // throw_on_cycle.
    const auto module_source = [](const std::string& rule, const std::string& resets)
    {
        return fmt::format(R"(
(:module (:symbol worker) (:arguments) (:registers) (:entry m0) (:memory m0)
  (:features (:concept (:symbol rooms) (:expression (c_atomic_state "at-robby"))))
  (:rules (:rule (:symbol step) (:expression (:source-memory m0) (:target-memory m0) {})))
  {}
))",
                           rule,
                           resets);
    };
    const auto policy = "(:policy (:conditions) (:effects))";
    const auto crule = R"((:crule (:action "move") (:arguments from to) (:conditions) (:xconditions) (:xeffects (enter (:argument to) (:concept rooms))) (:effects)))";
    for (const auto& [rule, resets] : { std::pair { std::string(policy), std::string("(:reset-spo)") }, std::pair { std::string(crule), std::string("") } })
    {
        const auto module_ = kr::policy::parse_module(module_source(rule, resets), domain.domain(), *repository);
        EXPECT_THROW(static_cast<void>(kr::policy::structural_termination(module_)), std::invalid_argument);
        EXPECT_THROW(static_cast<void>(kr::policy::incomplete_structural_termination(module_)), std::invalid_argument);
    }
}

TEST(RunirTests, PolicyStructuralTerminationDecreaseWithUnchangedReturnIsTerminating)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // m0 -> m1 decreases fn; m1 -> m0 keeps fn unchanged: every memory cycle
    // strictly decreases fn, so the module terminates.
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/terminating.module"), planning_task.domain().domain(), *repository);

    const auto incomplete_result = kr::policy::incomplete_structural_termination(module_);
    const auto result = kr::policy::structural_termination(module_);
    const auto without_incomplete = kr::policy::structural_termination(module_, kr::policy::default_max_features, false);
    const auto numericals = module_.features<kr::dl::NumericalTag>();

    EXPECT_TRUE(result.is_terminating());
    ASSERT_TRUE(result.incomplete_result.has_value());
    EXPECT_EQ(result.incomplete_result.value().status, incomplete_result.status);
    EXPECT_TRUE(without_incomplete.is_terminating());
    EXPECT_FALSE(without_incomplete.incomplete_result.has_value());
    EXPECT_FALSE(result.sieve_result.has_value());
    ASSERT_TRUE(without_incomplete.sieve_result.has_value());
    EXPECT_EQ(without_incomplete.sieve_result.value().counterexample, nullptr);
    EXPECT_TRUE(without_incomplete.sieve_result.value().surviving_rules.empty());
    ASSERT_EQ(without_incomplete.sieve_result.value().scc_results.size(), 1);
    EXPECT_TRUE(without_incomplete.sieve_result.value().scc_results.front().booleans.empty());
    ASSERT_EQ(without_incomplete.sieve_result.value().scc_results.front().numericals.size(), 1);
    EXPECT_EQ(without_incomplete.sieve_result.value().scc_results.front().numericals.front(), numericals.front());
}

TEST(RunirTests, PolicyStructuralTerminationUsesDoRuleEffects)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // The do edge declares fn unchanged, and the return edge decreases fn.
    // This is structurally terminating even though a do edge is in the memory cycle.
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/do_rule_effects.module"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);

    EXPECT_TRUE(result.is_terminating());
}

TEST(RunirTests, PolicyStructuralTerminationActionRulesUseEffectOverapproximation)
{
    const auto domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    for (const auto& [effect, terminating] : urd::Store<urd::sequence<std::pair<std::string, bool>>> { { "(unchanged n)", true },
                                                                                                       { "(decreases n)", true },
                                                                                                       { "(increases n)", false },
                                                                                                       { "", false } })
    {
        SCOPED_TRACE(effect);
        const auto module_source = [&](bool action_rule)
        {
            return fmt::format(R"(
(:module (:symbol worker) (:arguments) (:registers (:role selected))
  (:entry m0) (:memory m0 m1)
  (:features
    (:concept (:symbol All) (:expression (c_top)))
    (:query (:symbol Moves) (:expression (q_role (from to) (r_register selected))))
    (:numerical (:symbol n) (:expression (n_count (c_atomic_state "ball"))))
  )
  (:rules
    (:rule (:symbol outward)
      (:expression (:source-memory m0) (:target-memory m1)
        ({0} (:conditions (greater_zero n)) (:action "move") {1} (:effects {2}))
      )
    )
    (:rule (:symbol backward)
      (:expression (:source-memory m1) (:target-memory m0)
        (:policy (:conditions (greater_zero n)) (:effects (decreases n)))
      )
    )
  )
))",
                               action_rule ? ":action" : ":do",
                               action_rule ? "(:query Moves)" : "(:arguments All All)",
                               effect);
        };
        const auto action = kr::policy::parse_module(module_source(true), domain.domain(), *repository);
        const auto do_rule = kr::policy::parse_module(module_source(false), domain.domain(), *repository);
        for (const auto preprocessing : { false, true })
        {
            const auto action_result = kr::policy::structural_termination(action, kr::policy::default_max_features, preprocessing);
            const auto do_result = kr::policy::structural_termination(do_rule, kr::policy::default_max_features, preprocessing);
            EXPECT_EQ(action_result.is_terminating(), terminating);
            EXPECT_EQ(action_result.status, do_result.status);
        }
        const auto action_incomplete = kr::policy::incomplete_structural_termination(action);
        const auto do_incomplete = kr::policy::incomplete_structural_termination(do_rule);
        EXPECT_EQ(action_incomplete.is_terminating(), terminating);
        EXPECT_EQ(action_incomplete.status, do_incomplete.status);
        EXPECT_EQ(action_incomplete.surviving_rules.size(), do_incomplete.surviving_rules.size());

        const auto program_source = fmt::format(R"(
(:program (:entry root)
  (:module (:symbol root) (:arguments) (:registers) (:entry start) (:memory start done) (:features)
    (:rules
      (:rule (:symbol invoke)
        (:expression (:source-memory start) (:target-memory done)
          (:call (:conditions) (:callee worker) (:arguments) (:effects))
        )
      )
    )
  )
  {0}
))",
                                                module_source(true));
        const auto program = kr::policy::parse_program(program_source, domain.domain(), *repository);
        EXPECT_EQ(kr::policy::structural_termination(program).is_terminating(), terminating);
        EXPECT_EQ(kr::policy::incomplete_structural_termination(program).is_terminating(), terminating);
    }
}

TEST(RunirTests, PolicyStructuralTerminationLoadPreservesRegisterIndependentFeature)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // Loading r0 does not change the planning state and fn does not mention r0.
    // The load edge should therefore preserve fn, allowing the following
    // decreasing sketch edge to prove the memory cycle terminating.
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/load_independent.module"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);

    EXPECT_TRUE(result.is_terminating());
}

TEST(RunirTests, PolicyStructuralTerminationLoadUnconstrainsRegisterDependentFeature)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // Here fn is the cardinality of the concept stored in r0. The load edge
    // writes r0, so fn is unconstrained and can restore the ranking after the
    // decreasing edge; SIEVE must leave a counterexample cycle.
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/load_dependent.module"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_TRUE(result.sieve_result.has_value());
    ASSERT_NE(result.sieve_result.value().counterexample, nullptr);
}

TEST(RunirTests, PolicyStructuralTerminationFindsRegistersInsideQueries)
{
    const auto domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    for (const auto* expression : { "c_top", "c_register r0" })
    {
        auto source = read_fixture("kr/policy/dl/load_dependent.module");
        const auto position = source.find("(c_register r0)");
        ASSERT_NE(position, std::string::npos);
        source.replace(position,
                       std::string("(c_register r0)").size(),
                       std::string("(c_project x (q_project (x) (q_join (q_concept x (c_top)) (q_concept x (") + expression + ")))))");
        const auto module_ = kr::policy::parse_module(source, domain.domain(), *repository);
        for (const auto preprocessing : { false, true })
            EXPECT_EQ(kr::policy::structural_termination(module_, kr::policy::default_max_features, preprocessing).is_terminating(),
                      std::string(expression) == "c_top");
    }
}

TEST(RunirTests, PolicyStructuralTerminationLoadUnconstrainsRoleRegisterDependentFeature)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // Here fn counts objects reached through the role stored in r0. The load edge
    // writes r0, so fn is unconstrained and can restore the ranking after the
    // decreasing edge; SIEVE must leave a counterexample cycle.
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/role_load_dependent.module"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_TRUE(result.sieve_result.has_value());
    ASSERT_NE(result.sieve_result.value().counterexample, nullptr);
}

TEST(RunirTests, PolicyStructuralTerminationChoosePreservesBindingSemantics)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    for (const auto& fixture : { "load_independent", "load_dependent", "role_load_dependent" })
    {
        auto source = read_fixture(std::string("kr/policy/dl/") + fixture + ".module");
        source.replace(source.find("(:load"), 6, "(:choose");
        const auto module_ = kr::policy::parse_module(source, planning_domain.domain(), *repository);
        for (const auto preprocessing : { false, true })
            EXPECT_EQ(kr::policy::structural_termination(module_, kr::policy::default_max_features, preprocessing).is_terminating(),
                      std::string(fixture) == "load_independent");
    }
}

TEST(RunirTests, PolicyStructuralTerminationBindingEffectsOverrideImplicitPreservation)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    for (const auto* kind : { "load", "choose" })
        for (const auto* expression : { "c_top", "c_register selected" })
            for (const auto* effect : { "increases", "decreases", "unchanged" })
            {
                SCOPED_TRACE(::testing::Message() << kind << ": " << expression << ", " << effect);
                const auto source = std::string("(:module (:symbol binding) (:arguments) (:registers (:concept selected)) ")
                                    + "(:entry m0) (:memory m0) (:features (:concept (:symbol all) (:expression (c_top))) "
                                    + "(:boolean (:symbol b) (:expression (b_nonempty (c_top)))) " + "(:numerical (:symbol n) (:expression (n_count ("
                                    + expression + "))))) " + "(:rules (:rule (:symbol bind) (:expression (:source-memory m0) (:target-memory m0) (:" + kind
                                    + " (:conditions (greater_zero n)) (:concept all) (:register (:concept selected)) " + "(:effects (positive b) (" + effect
                                    + " n)))))))";
                const auto module_ = kr::policy::parse_module(source, planning_domain.domain(), *repository);
                // Counts are bounded on each finite instance, so either unopposed
                // strict direction terminates; unchanged admits a self-loop.
                for (const auto preprocessing : { false, true })
                    EXPECT_EQ(kr::policy::structural_termination(module_, kr::policy::default_max_features, preprocessing).is_terminating(),
                              std::string(effect) != "unchanged");
            }
}

TEST(RunirTests, PolicyStructuralTerminationUnconstrainedReturnIsNotTerminating)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // As above, but the return rule m1 -> m0 leaves fn unconstrained: the
    // memory cycle can restore fn, so termination cannot be proven.
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/non_terminating.module"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_TRUE(result.sieve_result.has_value());
    ASSERT_NE(result.sieve_result.value().counterexample, nullptr);

    // The counterexample cycle uses both rules and spans both memory states.
    auto rule_indices = urd::Store<urd::set<urd::index<kr::policy::RuleVariant>>> {};
    const auto& counterexample = *result.sieve_result.value().counterexample;
    for (const auto edge : std::views::iota(std::size_t { 0 }, counterexample.num_edges()))
        rule_indices.insert(counterexample.edge_value(edge).index());
    EXPECT_EQ(rule_indices.size(), 2);

    auto memory_state_indices = urd::Store<urd::set<urd::index<kr::policy::MemoryState>>> {};
    for (const auto vertex : counterexample.vertices())
        memory_state_indices.insert(counterexample.vertex_value(vertex).memory_state.index());
    EXPECT_EQ(memory_state_indices.size(), 2);
}

TEST(RunirTests, PolicyStructuralTerminationPreservesSparseMemoryStateIdentities)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    for (const auto* name : { "unused_before", "m1", "unused_between", "m0" })
    {
        auto data = urd::data<kr::policy::MemoryState>(std::string(name));
        repository->insert(data);
    }
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/non_terminating.module"), planning_task.domain().domain(), *repository);
    const auto memory_states = module_.memory_states();
    ASSERT_EQ(memory_states.size(), 2);
    EXPECT_EQ(memory_states[0].index(), urd::index<kr::policy::MemoryState>(1));
    EXPECT_EQ(memory_states[1].index(), urd::index<kr::policy::MemoryState>(3));
    EXPECT_EQ(memory_states[0].name(), "m1");
    EXPECT_EQ(memory_states[1].name(), "m0");

    for (const auto preprocessing : { false, true })
    {
        SCOPED_TRACE(preprocessing);
        const auto result = kr::policy::structural_termination(module_, kr::policy::default_max_features, preprocessing);
        ASSERT_FALSE(result.is_terminating());
        ASSERT_TRUE(result.sieve_result.has_value());
        ASSERT_NE(result.sieve_result.value().counterexample, nullptr);
        const auto& graph = *result.sieve_result.value().counterexample;
        ASSERT_GT(graph.num_edges(), 0);
        for (const auto edge : graph.edges())
            std::visit(
                [&](auto rule)
                {
                    EXPECT_EQ(graph.vertex_value(graph.source(edge)).memory_state.index(), rule.source().index());
                    if constexpr (requires { rule.target(); })
                        EXPECT_EQ(graph.vertex_value(graph.target(edge)).memory_state.index(), rule.target().index());
                    else
                        ADD_FAILURE() << "Terminal rules cannot label structural termination edges.";
                },
                graph[edge].variant());
    }
}

TEST(RunirTests, PolicyStructuralTerminationIgnoresOneWayBridgeBetweenMemoryCycles)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // m0 <-> m1 terminates on fa, m2 <-> m3 does not terminate on fb, and
    // the one-way bridge m1 -> m2 cannot participate in a cycle.
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/one_way_bridge.module"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);

    ASSERT_FALSE(result.is_terminating());
    ASSERT_TRUE(result.sieve_result.has_value());
    ASSERT_NE(result.sieve_result.value().counterexample, nullptr);

    auto rules = urd::Store<urd::set<urd::index<kr::policy::RuleVariant>>> {};
    const auto& counterexample = *result.sieve_result.value().counterexample;
    for (const auto edge : std::views::iota(std::size_t { 0 }, counterexample.num_edges()))
        rules.insert(counterexample.edge_value(edge).index());
    EXPECT_EQ(rules.size(), 2);

    auto memory_states = urd::Store<urd::set<std::string>, urd::sorted> {};
    for (const auto vertex : counterexample.vertices())
        memory_states.emplace(counterexample.vertex_value(vertex).memory_state.name());
    EXPECT_EQ(memory_states, (urd::Store<urd::set<std::string>, urd::sorted> { "m2", "m3" }));
}

TEST(RunirTests, PolicySurvivingRulesRetainOnlyResidualLabelsAcrossRuleVariants)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const std::pair<const char*, urd::Store<urd::set<std::string>, urd::sorted>> cases[] = {
        { "kr/policy/dl/one_way_bridge.module", { "auto31", "auto33" } },
        { "kr/policy/dl/load_dependent.module", { "auto13", "auto15" } },
        { "kr/policy/dl/projected_components.module", { "keep_n0", "keep_n1", "to_false", "to_true" } },
    };

    for (const auto& [fixture, expected] : cases)
    {
        SCOPED_TRACE(fixture);
        const auto module_ = kr::policy::parse_module(read_fixture(fixture), planning_task.domain().domain(), *repository);
        for (const auto preprocessing : { false, true })
        {
            SCOPED_TRACE(preprocessing);
            const auto result = kr::policy::structural_termination(module_, kr::policy::default_max_features, preprocessing);
            ASSERT_TRUE(result.sieve_result.has_value());
            const auto& rules = result.sieve_result.value().surviving_rules;
            auto symbols = urd::Store<urd::set<std::string>, urd::sorted> {};
            for (const auto rule : rules)
                symbols.emplace(rule.symbol());
            EXPECT_EQ(rules.size(), expected.size());
            EXPECT_EQ(symbols, expected);
            ASSERT_NE(result.sieve_result.value().counterexample, nullptr);
            auto edge_symbols = urd::Store<urd::set<std::string>, urd::sorted> {};
            const auto& counterexample = *result.sieve_result.value().counterexample;
            for (const auto edge : std::views::iota(std::size_t { 0 }, counterexample.num_edges()))
                edge_symbols.emplace(counterexample.edge_value(edge).symbol());
            EXPECT_EQ(symbols, edge_symbols);
        }
    }
}

TEST(RunirTests, PolicyStructuralTerminationLiftsProjectedComponentsToGlobalAxes)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/projected_components.module"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);
    const auto booleans = module_.features<kr::dl::BooleanTag>();
    const auto numericals = module_.features<kr::dl::NumericalTag>();

    ASSERT_FALSE(result.is_terminating());
    ASSERT_TRUE(result.sieve_result.has_value());
    ASSERT_NE(result.sieve_result.value().counterexample, nullptr);
    ASSERT_EQ(booleans.size(), 1);
    ASSERT_EQ(numericals.size(), 2);
    ASSERT_EQ(result.sieve_result.value().scc_results.size(), 3);
    auto saw_boolean_component = false;
    auto numerical_components = urd::Store<urd::set<std::size_t>, urd::sorted> {};
    for (const auto& scc_result : result.sieve_result.value().scc_results)
    {
        ASSERT_EQ(scc_result.booleans.size() + scc_result.numericals.size(), 1);
        if (!scc_result.booleans.empty())
        {
            EXPECT_EQ(scc_result.booleans.front(), booleans.front());
            saw_boolean_component = true;
        }
        else if (scc_result.numericals.front() == numericals[0])
            numerical_components.insert(0);
        else
        {
            EXPECT_EQ(scc_result.numericals.front(), numericals[1]);
            numerical_components.insert(1);
        }
    }
    EXPECT_TRUE(saw_boolean_component);
    EXPECT_EQ(numerical_components, (urd::Store<urd::set<std::size_t>, urd::sorted> { 0, 1 }));

    auto memory_states = urd::Store<urd::set<std::string>, urd::sorted> {};
    auto saw_positive_n0 = false;
    auto saw_positive_n1 = false;
    for (const auto vertex : result.sieve_result.value().counterexample->vertices())
    {
        const auto& label = result.sieve_result.value().counterexample->vertex_value(vertex);
        EXPECT_LE(label.boolean_values, 1);
        EXPECT_LE(label.numerical_values, 3);
        memory_states.emplace(label.memory_state.name());
        if (label.memory_state.name() == "m0")
            EXPECT_EQ(label.numerical_values, 0);
        else if (label.memory_state.name() == "m1")
        {
            EXPECT_EQ(label.boolean_values, 0);
            EXPECT_EQ(label.numerical_values & 1, 0);
            saw_positive_n1 |= (label.numerical_values & 2) != 0;
        }
        else
        {
            EXPECT_EQ(label.boolean_values, 0);
            EXPECT_EQ(label.numerical_values & 2, 0);
            saw_positive_n0 |= (label.numerical_values & 1) != 0;
        }
    }
    EXPECT_EQ(memory_states, (urd::Store<urd::set<std::string>, urd::sorted> { "m0", "m1", "m2" }));
    EXPECT_TRUE(saw_positive_n0);
    EXPECT_TRUE(saw_positive_n1);

    auto rule_symbols = urd::Store<urd::set<std::string>, urd::sorted> {};
    for (const auto edge : std::views::iota(std::size_t { 0 }, result.sieve_result.value().counterexample->num_edges()))
        rule_symbols.emplace(result.sieve_result.value().counterexample->edge_value(edge).symbol());
    EXPECT_EQ(rule_symbols, (urd::Store<urd::set<std::string>, urd::sorted> { "keep_n0", "keep_n1", "to_false", "to_true" }));
    EXPECT_EQ(result.sieve_result.value().surviving_rules.size(), 4);
    EXPECT_LT(vefr::find_cycle(*result.sieve_result.value().counterexample).size(), result.sieve_result.value().surviving_rules.size());
}

TEST(RunirTests, PolicyStructuralTerminationAppliesFeatureLimitPerResidualComponent)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/split_features.module"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);
    const auto numericals = module_.features<kr::dl::NumericalTag>();

    EXPECT_FALSE(result.is_terminating());
    EXPECT_EQ(numericals.size(), 15);
    ASSERT_TRUE(result.sieve_result.has_value());
    ASSERT_NE(result.sieve_result.value().counterexample, nullptr);
    const auto& counterexample = *result.sieve_result.value().counterexample;
    for (const auto vertex : counterexample.vertices())
        EXPECT_LT(counterexample.vertex_value(vertex).numerical_values, std::uint64_t { 1 } << 15);
}

TEST(RunirTests, PolicyStructuralTerminationAcyclicProgramCallsAreTerminating)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto program = kr::policy::parse_program(read_fixture("kr/policy/dl/acyclic_calls.program"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(program);

    EXPECT_TRUE(result.is_terminating());
    EXPECT_EQ(result.module_results.size(), 2);
    EXPECT_TRUE(result.recursive_call_rules.empty());
}

TEST(RunirTests, PolicyStructuralTerminationRecursiveProgramCallsAreUnknown)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    // Each module is locally acyclic, so per-module structural termination is insufficient. The program-level call
    // graph root -> leaf -> root is a recursive module cycle, and no measure (the modules have no features) bounds it.
    const auto program = kr::policy::parse_program(read_fixture("kr/policy/dl/recursive_calls.program"), planning_task.domain().domain(), *repository);

    const auto result = kr::policy::structural_termination(program);

    EXPECT_EQ(result.status, kr::policy::StructuralTerminationStatus::UNKNOWN);
    EXPECT_EQ(result.module_results.size(), 2);
    ASSERT_FALSE(result.recursive_call_rules.empty());
    EXPECT_TRUE(result.module_results[0].is_terminating());
    EXPECT_TRUE(result.module_results[1].is_terminating());
}

namespace
{

auto program_termination(const std::string& fixture)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto program = kr::policy::parse_program(read_fixture(fixture), planning_domain.domain(), *repository);
    auto symbols = urd::Store<urd::sequence<std::string>> {};
    const auto result = kr::policy::structural_termination(program);
    for (const auto& rule : result.recursive_call_rules)
        symbols.emplace_back(rule.symbol());
    return std::pair(result.status, symbols);
}

}  // namespace

TEST(RunirTests, PolicyStructuralTerminationRecursionDecreasingAMeasureIsTerminating)
{
    // root decreases `held` on the way from its entry to its recursive call: the call depth is bounded by `held`.
    const auto [status, recursive] = program_termination("kr/policy/dl/bounded_recursion.program");
    EXPECT_EQ(status, kr::policy::StructuralTerminationStatus::TERMINATING);
    EXPECT_TRUE(recursive.empty());
}

TEST(RunirTests, PolicyStructuralTerminationRecursionWithoutMeasureIsUnknown)
{
    // The step before the recursive call may change `held` arbitrarily: no measure bounds the call depth.
    const auto [status, recursive] = program_termination("kr/policy/dl/unbounded_recursion.program");
    EXPECT_EQ(status, kr::policy::StructuralTerminationStatus::UNKNOWN);
    EXPECT_EQ(recursive, (urd::Store<urd::sequence<std::string>> { "recurse" }));
}

TEST(RunirTests, PolicyStructuralTerminationMutualRecursionDecreasingASharedMeasureIsTerminating)
{
    // root -> leaf -> root: root decreases `held`, a feature of both modules, before calling leaf; leaf calls root at
    // once, leaving it unchanged.
    const auto [status, recursive] = program_termination("kr/policy/dl/bounded_mutual_recursion.program");
    EXPECT_EQ(status, kr::policy::StructuralTerminationStatus::TERMINATING);
    EXPECT_TRUE(recursive.empty());
}

TEST(RunirTests, PolicyStructuralTerminationPreservesCallLabelsAndOrder)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto original = kr::policy::parse_program(read_fixture("kr/policy/dl/ordered_calls.program"), planning_domain.domain(), *repository);

    for (const auto omit_target : { false, true })
    {
        auto data = runir::tests::copy_fields(*original.context()[original.index()]);
        if (omit_target)
            data.modules.pop_back();
        const auto program = repository->insert(data).first;
        auto expected = urd::Store<urd::sequence<std::string>> { "self", "first", "second", "back", "unreachable" };
        if (omit_target)
            expected.insert(expected.begin(), "missing");
        const auto check = [&](const auto& result)
        {
            EXPECT_FALSE(result.is_terminating());
            EXPECT_EQ(result.module_results.size(), omit_target ? 3 : 4);
            for (const auto& module_result : result.module_results)
                EXPECT_TRUE(module_result.is_terminating());
            auto actual = urd::Store<urd::sequence<std::string>> {};
            for (const auto& rule : result.recursive_call_rules)
                actual.emplace_back(rule.symbol());
            EXPECT_EQ(actual, expected);
        };
        check(kr::policy::incomplete_structural_termination(program));
        check(kr::policy::structural_termination(program));
        check(kr::policy::structural_termination(program, kr::policy::default_max_features, false));
    }
}

namespace
{

auto counterexample_rules(const kr::policy::ModuleSieveStructuralTerminationResult& sieve)
    -> urd::Store<urd::set<urd::index<kr::policy::RuleVariant>>, urd::sorted>
{
    auto rules = urd::Store<urd::set<urd::index<kr::policy::RuleVariant>>, urd::sorted> {};
    for (const auto edge : std::views::iota(std::size_t { 0 }, sieve.counterexample->num_edges()))
        rules.insert(sieve.counterexample->edge_value(edge).index());
    auto surviving = urd::Store<urd::set<urd::index<kr::policy::RuleVariant>>, urd::sorted> {};
    for (const auto rule : sieve.surviving_rules)
        surviving.insert(rule.index());
    EXPECT_EQ(surviving.size(), sieve.surviving_rules.size());
    EXPECT_EQ(surviving, rules);
    return rules;
}

auto module_rules(kr::policy::ModuleView module_) -> urd::Store<urd::set<urd::index<kr::policy::RuleVariant>>, urd::sorted>
{
    auto rules = urd::Store<urd::set<urd::index<kr::policy::RuleVariant>>, urd::sorted> {};
    for (const auto transitions : module_.memory_transitions())
        for (const auto rule : transitions)
            rules.insert(rule.index());
    return rules;
}

}  // namespace

TEST(RunirTests, PolicyStructuralTerminationOneMemoryFixturesMatch)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto suite = load_fixture_json("kr/policy/structural_termination.json");
    const auto& cases = ygg::common::as_array(ygg::common::require_member(ygg::common::as_object(suite, "suite"), "modules", "suite"), "suite.modules");

    for (const auto& value : cases)
    {
        const auto& test_case = ygg::common::as_object(value, "case");
        const auto module_ =
            kr::policy::parse_module(read_fixture(ygg::common::as_string(test_case, "file", "case")), planning_domain.domain(), *repository);
        EXPECT_EQ(kr::policy::structural_termination(module_).is_terminating(), ygg::common::as_bool(test_case, "terminating", "case"))
            << ygg::common::as_string(test_case, "name", "case");
    }
}

TEST(RunirTests, PolicyStructuralTerminationOneMemoryBooleanOscillatorCounterexample)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/oscillator.module"), planning_domain.domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);
    const auto booleans = module_.features<kr::dl::BooleanTag>();
    ASSERT_FALSE(result.is_terminating());
    ASSERT_TRUE(result.incomplete_result.has_value());
    EXPECT_EQ(result.incomplete_result.value().status, kr::policy::IncompleteStructuralTerminationStatus::UNKNOWN);
    ASSERT_TRUE(result.sieve_result.has_value());
    ASSERT_NE(result.sieve_result.value().counterexample, nullptr);
    EXPECT_EQ(result.sieve_result.value().counterexample->num_vertices(), 2);
    EXPECT_EQ(result.sieve_result.value().counterexample->num_edges(), 2);
    EXPECT_EQ(counterexample_rules(result.sieve_result.value()), module_rules(module_));
    ASSERT_EQ(result.sieve_result.value().scc_results.size(), 1);
    ASSERT_EQ(result.sieve_result.value().scc_results.front().booleans.size(), 1);
    EXPECT_EQ(result.sieve_result.value().scc_results.front().booleans.front(), booleans.front());
    EXPECT_TRUE(result.sieve_result.value().scc_results.front().numericals.empty());
}

TEST(RunirTests, PolicyStructuralTerminationOneMemoryNumericalCycleCounterexample)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/numerical_cycle.module"), planning_domain.domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);
    const auto numericals = module_.features<kr::dl::NumericalTag>();
    ASSERT_FALSE(result.is_terminating());
    ASSERT_TRUE(result.sieve_result.has_value());
    ASSERT_NE(result.sieve_result.value().counterexample, nullptr);
    EXPECT_GE(result.sieve_result.value().counterexample->num_edges(), 2);
    EXPECT_EQ(counterexample_rules(result.sieve_result.value()), module_rules(module_));
    ASSERT_EQ(result.sieve_result.value().scc_results.size(), 1);
    EXPECT_TRUE(result.sieve_result.value().scc_results.front().booleans.empty());
    ASSERT_EQ(result.sieve_result.value().scc_results.front().numericals.size(), 1);
    EXPECT_EQ(result.sieve_result.value().scc_results.front().numericals.front(), numericals.front());
}

TEST(RunirTests, PolicyStructuralTerminationOneMemorySurvivingRulesIncludeDisjointCycles)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::parse_module(R"((:module (:symbol worker) (:arguments) (:registers) (:entry m0) (:memory m0) (:features (:boolean (:symbol b) (:expression (b_nonempty (c_atomic_state "at-robby"))))) (:rules (:rule (:symbol shared) (:expression (:source-memory m0) (:target-memory m0) (:policy (:conditions) (:effects (unchanged b))))) (:rule (:symbol false_loop) (:expression (:source-memory m0) (:target-memory m0) (:policy (:conditions (negative b)) (:effects (unchanged b))))) (:rule (:symbol true_loop) (:expression (:source-memory m0) (:target-memory m0) (:policy (:conditions (positive b)) (:effects (unchanged b))))) )))",
                                                       planning_domain.domain(),
                                                       *repository);

    for (const auto preprocessing : { false, true })
    {
        SCOPED_TRACE(preprocessing);
        const auto result = kr::policy::structural_termination(module_, kr::policy::default_max_features, preprocessing);
        ASSERT_FALSE(result.is_terminating());
        ASSERT_TRUE(result.sieve_result.has_value());
        const auto& sieve = result.sieve_result.value();
        ASSERT_NE(sieve.counterexample, nullptr);
        EXPECT_EQ(sieve.counterexample->num_vertices(), 2);
        EXPECT_EQ(sieve.counterexample->num_edges(), 4);
        EXPECT_EQ(counterexample_rules(sieve), module_rules(module_));
        EXPECT_EQ(sieve.surviving_rules.size(), 3);
        EXPECT_EQ(vefr::find_cycle(*sieve.counterexample).size(), 1);
    }
}

TEST(RunirTests, PolicyStructuralTerminationOneMemoryTppDetails)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ = kr::policy::parse_module(read_fixture("kr/policy/dl/tpp.module"), planning_domain.domain(), *repository);

    const auto result = kr::policy::structural_termination(module_);
    const auto without_incomplete = kr::policy::structural_termination(module_, 3, false);
    EXPECT_TRUE(result.is_terminating());
    ASSERT_TRUE(result.incomplete_result.has_value());
    EXPECT_EQ(result.incomplete_result.value().status, kr::policy::IncompleteStructuralTerminationStatus::TERMINATING);
    EXPECT_FALSE(result.sieve_result.has_value());
    ASSERT_TRUE(without_incomplete.sieve_result.has_value());
    EXPECT_EQ(without_incomplete.sieve_result.value().counterexample, nullptr);
    EXPECT_TRUE(without_incomplete.sieve_result.value().surviving_rules.empty());
    ASSERT_EQ(without_incomplete.sieve_result.value().scc_results.size(), 1);
    EXPECT_TRUE(without_incomplete.sieve_result.value().scc_results.front().booleans.empty());
    EXPECT_EQ(without_incomplete.sieve_result.value().scc_results.front().numericals.size(), 3);
}

TEST(RunirTests, PolicyStructuralTerminationOneMemoryGripperFactoryModuleIsTerminating)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    const auto module_ =
        kr::policy::ModuleFactory::create(kr::policy::ModuleSpecification::GRIPPER_FRANCE_ET_AL_AAAI2021, planning_domain.domain(), *repository);
    EXPECT_TRUE(kr::policy::structural_termination(module_).is_terminating());
}

}  // namespace runir::tests
