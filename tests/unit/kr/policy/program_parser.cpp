// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "fixtures.hpp"
#include "module_fixtures.hpp"
#include "record_copy.hpp"

#include <boost/variant/get.hpp>
#include <cista/serialization.h>
#include <concepts>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <runir/kr/datalog/syntax/query_repository.hpp>
#include <runir/kr/dl/repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/syntactic_complexity.hpp>
#include <runir/kr/errors.hpp>
#include <runir/kr/policy/dl/module_factory.hpp>
#include <runir/kr/policy/dl/parser.hpp>
#include <runir/kr/policy/dl/parser/parser.hpp>
#include <runir/kr/policy/formatter.hpp>
#include <runir/kr/policy/repository.hpp>
#include <runir/kr/policy/syntactic_complexity.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <tyr/formalism/planning/parser.hpp>
#include <yggdrasil/serialization/json.hpp>

namespace runir::tests
{

namespace
{

template<typename FeatureTag, kr::dl::CategoryTag Category>
auto create_feature(kr::policy::Repository& repository, urd::index<kr::dl::Constructor<Category>> expression, const std::string& name)
{
    auto concrete_data = urd::data<kr::policy::ConcreteFeature<FeatureTag>>(expression, name);
    const auto concrete = repository.insert(concrete_data).first;
    auto feature_data = urd::data<kr::policy::Feature<FeatureTag>>(concrete.index());
    return repository.insert(feature_data).first;
}

}  // namespace

TEST(RunirTests, PolicySyntacticComplexityAggregatesDeclaredFeatures)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto planning_domain = tyr::formalism::Parser(domain).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto concept_expression = create_top_concept(*dl_repository);
    const auto role = kr::policy::dl::parse_role("(r_universal)", planning_domain.domain(), *dl_repository);
    const auto boolean = kr::policy::dl::parse_boolean("(b_nonempty (c_top))", planning_domain.domain(), *dl_repository);
    const auto numerical = kr::policy::dl::parse_numerical("(n_count (c_top))", planning_domain.domain(), *dl_repository);
    const auto concept_feature = create_feature<kr::dl::ConceptTag>(*repository, concept_expression.index(), "concept");
    const auto role_feature = create_feature<kr::dl::RoleTag>(*repository, role.index(), "role");
    const auto boolean_feature = create_feature<kr::dl::BooleanTag>(*repository, boolean.index(), "boolean");
    const auto numerical_feature = create_feature<kr::dl::NumericalTag>(*repository, numerical.index(), "numerical");

    const auto expect_feature_complexity = [](auto feature, std::size_t expected)
    {
        const auto concrete = std::visit([](auto view) { return kr::dl::semantics::syntactic_complexity(view.feature()); }, feature.variant());
        EXPECT_EQ(kr::policy::syntactic_complexity(feature), concrete);
        EXPECT_EQ(concrete,
                  kr::dl::semantics::syntactic_complexity(std::visit([](auto concrete_feature) { return concrete_feature.feature(); }, feature.variant())));
        EXPECT_EQ(concrete, expected);
    };
    expect_feature_complexity(concept_feature, 1);
    expect_feature_complexity(role_feature, 1);
    expect_feature_complexity(boolean_feature, 2);
    expect_feature_complexity(numerical_feature, 2);

    const auto all_entry = create_memory_state(*repository, "all_entry");
    auto all_data = make_module_data(*repository, "all");
    all_data.entry_memory_state = all_entry.index();
    all_data.memory_states.push_back(all_entry.index());
    all_data.concept_features.push_back(concept_feature.index());
    all_data.role_features.push_back(role_feature.index());
    all_data.boolean_features.push_back(boolean_feature.index());
    all_data.numerical_features.push_back(numerical_feature.index());
    kr::policy::canonicalize(all_data);
    const auto all = repository->insert(all_data).first;

    const auto shared_feature = create_feature<kr::dl::BooleanTag>(*repository, boolean.index(), "shared");
    const auto shared_entry = create_memory_state(*repository, "shared_entry");
    auto shared_data = make_module_data(*repository, "shared");
    shared_data.entry_memory_state = shared_entry.index();
    shared_data.memory_states.push_back(shared_entry.index());
    shared_data.boolean_features.push_back(shared_feature.index());
    kr::policy::canonicalize(shared_data);
    const auto shared = repository->insert(shared_data).first;

    EXPECT_EQ(kr::policy::syntactic_complexity(all), 6);
    EXPECT_EQ(kr::policy::syntactic_complexity(shared), 2);
    EXPECT_EQ(kr::policy::syntactic_complexity(create_program(*repository, all, { all, shared })), 8);

    const auto empty_entry = create_memory_state(*repository, "empty_entry");
    const auto empty = create_module(*repository, "empty", empty_entry, { empty_entry });
    EXPECT_EQ(kr::policy::syntactic_complexity(empty), 0);
    EXPECT_EQ(kr::policy::syntactic_complexity(create_program(*repository, empty, { empty })), 0);
}

TEST(RunirTests, PolicyModuleParserLowersArgumentRegisterMemorySections)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto description = read_fixture("kr/policy/executor/module_parser_lowers_argument_register_memory_sections/description.module");

    const auto module_ = kr::policy::dl::parse_module(description, planning_task.domain().domain(), *repository);
    EXPECT_EQ(module_.symbol().name(), "entry");
    EXPECT_EQ(module_.arguments<kr::dl::ConceptTag>().size(), 1);
    EXPECT_EQ(module_.arguments<kr::dl::RoleTag>().size(), 1);
    EXPECT_EQ(module_.arguments<kr::dl::BooleanTag>().size(), 1);
    EXPECT_EQ(module_.arguments<kr::dl::NumericalTag>().size(), 1);
    EXPECT_EQ(module_.registers<kr::dl::ConceptTag>().size(), 1);
    EXPECT_EQ(module_.registers<kr::dl::RoleTag>().size(), 1);
    EXPECT_EQ(module_.features<kr::dl::ConceptTag>().size(), 1);
    EXPECT_EQ(module_.entry_memory_state().name(), "m0");
    EXPECT_EQ(module_.memory_states().size(), 2);
}

TEST(RunirTests, PolicyModuleParserLowersNamedCalleesWithoutPreexistingModules)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto caller_description =
        read_fixture("kr/policy/executor/module_parser_lowers_named_callees_without_preexisting_modules/caller_description.module");
    const auto callee_description =
        read_fixture("kr/policy/executor/module_parser_lowers_named_callees_without_preexisting_modules/callee_description.module");

    const auto modules = kr::policy::dl::parse_modules({ caller_description, callee_description }, planning_task.domain().domain(), *repository);
    ASSERT_EQ(modules.size(), 2);
    EXPECT_EQ(modules[0].symbol().name(), "caller");
    EXPECT_EQ(modules[1].symbol().name(), "callee");

    ASSERT_EQ(modules[0].context()[modules[0].index()]->memory_transitions.size(), 1);
    const auto rules = modules[0].memory_transitions()[0];
    ASSERT_FALSE(rules.empty());
    auto found_call_rule = false;
    std::visit(
        [&](auto rule)
        {
            using RuleView = std::decay_t<decltype(rule)>;
            if constexpr (std::same_as<RuleView, kr::policy::RuleView<kr::policy::CallTag>>)
            {
                found_call_rule = true;
                EXPECT_EQ(rule.callee().name(), "callee");
            }
        },
        rules.front().variant());
    EXPECT_TRUE(found_call_rule) << "Expected call rule.";
}

TEST(RunirTests, PolicyModuleParserRejectsInvalidModuleSets)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto caller_with_argument = read_fixture("kr/policy/executor/module_parser_rejects_invalid_module_sets/caller_with_argument.module");
    const auto callee_without_arguments =
        read_fixture("kr/policy/executor/module_parser_lowers_named_callees_without_preexisting_modules/callee_description.module");
    EXPECT_THROW(kr::policy::dl::parse_modules({ caller_with_argument, callee_without_arguments }, planning_task.domain().domain(), *repository),
                 std::runtime_error);

    const auto duplicate_callee =
        read_fixture("kr/policy/executor/module_parser_lowers_named_callees_without_preexisting_modules/callee_description.module");
    EXPECT_THROW(kr::policy::dl::parse_modules({ callee_without_arguments, duplicate_callee }, planning_task.domain().domain(), *repository),
                 std::runtime_error);
}

TEST(RunirTests, PolicyModuleParserRejectsInvalidDoActions)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto unknown_action = read_fixture("kr/policy/executor/module_parser_rejects_invalid_do_actions/unknown_action.module");
    try
    {
        kr::policy::dl::parse_module(unknown_action, planning_task.domain().domain(), *repository);
        FAIL() << "Expected a do-action missing from the domain to be rejected.";
    }
    catch (const kr::UndefinedSymbolError& error)
    {
        EXPECT_EQ(error.message(), fmt::format("Undefined action in domain '{}': missing-action", planning_task.domain().domain().name().str()));
        EXPECT_TRUE(error.diagnostic().location.has_value()) << error.what();
    }

    const auto wrong_arity = std::string(read_fixture("kr/policy/executor/module_parser_rejects_invalid_do_actions/wrong_arity.module"));
    try
    {
        [[maybe_unused]] const auto module_ = kr::policy::dl::parse_module(wrong_arity, planning_task.domain().domain(), *repository);
        FAIL() << "Expected wrong do-action arity to be rejected.";
    }
    catch (const std::runtime_error& err)
    {
        EXPECT_NE(std::string(err.what()).find("Arity mismatch for action move: expected 2, got 0"), std::string::npos) << err.what();
    }

    const auto undeclared_argument_feature = read_fixture("kr/policy/executor/module_parser_rejects_invalid_do_actions/undeclared_argument_feature.module");
    try
    {
        [[maybe_unused]] const auto module_ = kr::policy::dl::parse_module(undeclared_argument_feature, planning_task.domain().domain(), *repository);
        FAIL() << "Expected undeclared do-argument concept feature to be rejected.";
    }
    catch (const std::runtime_error& err)
    {
        EXPECT_NE(std::string(err.what()).find("Undefined feature: Missing"), std::string::npos) << err.what();
    }

    const auto inline_argument_expression = read_fixture("kr/policy/executor/module_parser_rejects_invalid_do_actions/inline_argument_expression.module");
    EXPECT_THROW(kr::policy::dl::parse_module(inline_argument_expression, planning_task.domain().domain(), *repository), ygg::diagnostics::ParseError);
}

TEST(RunirTests, PolicyModuleParserRejectsInvalidSections)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto expect_parse_error_containing = [&](const auto& module_text, const std::string& expected_fragment)
    {
        try
        {
            [[maybe_unused]] const auto module_ = kr::policy::dl::parse_module(module_text, planning_task.domain().domain(), *repository);
            FAIL() << "Expected module parser error containing: " << expected_fragment;
        }
        catch (const std::runtime_error& err)
        {
            EXPECT_NE(std::string(err.what()).find(expected_fragment), std::string::npos) << err.what();
        }
    };

    const auto missing_transitions = read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/missing_transitions.module");
    EXPECT_THROW(kr::policy::dl::parse_module(missing_transitions, planning_task.domain().domain(), *repository), std::runtime_error);

    const auto duplicate_memory = read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/duplicate_memory.module");
    EXPECT_THROW(kr::policy::dl::parse_module(duplicate_memory, planning_task.domain().domain(), *repository), std::runtime_error);

    const auto empty_memory = read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/empty_memory.module");
    EXPECT_THROW(kr::policy::dl::parse_module(empty_memory, planning_task.domain().domain(), *repository), std::runtime_error);

    const auto duplicate_register_identifier =
        read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/duplicate_register_identifier.module");
    expect_parse_error_containing(duplicate_register_identifier, "Duplicate concept register definition: r0");

    const auto duplicate_argument_identifier =
        read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/duplicate_argument_identifier.module");
    expect_parse_error_containing(duplicate_argument_identifier, "Duplicate concept argument definition: x");

    const auto out_of_range_argument = read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/out_of_range_argument.module");
    expect_parse_error_containing(out_of_range_argument, "Undefined concept argument: missing");

    const auto out_of_range_expression_argument =
        std::string(read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/out_of_range_expression_argument.module"));
    try
    {
        [[maybe_unused]] const auto module_ = kr::policy::dl::parse_module(out_of_range_expression_argument, planning_task.domain().domain(), *repository);
        FAIL() << "Expected unknown expression argument to be rejected.";
    }
    catch (const std::runtime_error& err)
    {
        EXPECT_NE(std::string(err.what()).find("Undefined concept argument: missing"), std::string::npos) << err.what();
    }

    const auto undeclared_expression_register =
        read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/undeclared_expression_register.module");
    EXPECT_THROW(kr::policy::dl::parse_module(undeclared_expression_register, planning_task.domain().domain(), *repository), std::runtime_error);

    const auto duplicate_rule_section = read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/duplicate_rule_section.module");
    EXPECT_THROW(kr::policy::dl::parse_module(duplicate_rule_section, planning_task.domain().domain(), *repository), std::runtime_error);

    const auto invalid_rule_section = read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/invalid_rule_section.module");
    EXPECT_THROW(kr::policy::dl::parse_module(invalid_rule_section, planning_task.domain().domain(), *repository), std::runtime_error);

    const auto flat_load_register = read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/flat_load_register.module");
    EXPECT_THROW(kr::policy::dl::parse_module(flat_load_register, planning_task.domain().domain(), *repository), std::runtime_error);

    const auto mismatched_load_register = read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/mismatched_load_register.module");
    EXPECT_THROW(kr::policy::dl::parse_module(mismatched_load_register, planning_task.domain().domain(), *repository), std::runtime_error);

    EXPECT_THROW(kr::policy::dl::parse_program(read_fixture("kr/policy/executor/module_parser_rejects_invalid_sections/case_14.program"),
                                                planning_task.domain().domain(),
                                                *repository),
                 std::runtime_error);
}

TEST(RunirTests, PolicyProgramParserRejectsInvalidProgramWiring)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    EXPECT_THROW(kr::policy::dl::parse_program(read_fixture("kr/policy/executor/program_parser_rejects_invalid_program_wiring/case_2.program"),
                                                planning_task.domain().domain(),
                                                *repository),
                 std::runtime_error);
    EXPECT_THROW(kr::policy::dl::parse_program(read_fixture("kr/policy/executor/program_parser_rejects_invalid_program_wiring/case_3.program"),
                                                planning_task.domain().domain(),
                                                *repository),
                 std::runtime_error);
    EXPECT_THROW(kr::policy::dl::parse_program(read_fixture("kr/policy/executor/program_parser_rejects_invalid_program_wiring/auto11.program"),
                                                planning_task.domain().domain(),
                                                *repository),
                 std::runtime_error);
}

TEST(RunirTests, PolicyModuleParserReadsPaperFactoryDescriptions)
{
    const auto on = kr::policy::dl::parser::parse_module_ast(kr::policy::dl::ModuleFactory::create_on_bonet_et_al_icaps2024_description());
    EXPECT_EQ(on.name.text, "on");
    EXPECT_EQ(on.arguments.size(), 2);
    auto concept_register_count = static_cast<size_t>(0);
    auto role_register_count = static_cast<size_t>(0);
    for (const auto& reg : on.registers)
    {
        boost::apply_visitor(
            [&](const auto& concrete)
            {
                using Register = std::remove_cvref_t<decltype(concrete)>;
                if constexpr (std::same_as<Register, kr::policy::dl::ast::Register<kr::dl::ConceptTag>>)
                    ++concept_register_count;
                else if constexpr (std::same_as<Register, kr::policy::dl::ast::Register<kr::dl::RoleTag>>)
                    ++role_register_count;
            },
            reg.get());
    }
    EXPECT_EQ(concept_register_count, 2);
    EXPECT_EQ(role_register_count, 0);
    EXPECT_EQ(on.memory_states.size(), 9);
    EXPECT_EQ(on.rule_entries.size(), 14);
    const auto* stack_rule = boost::get<kr::policy::dl::ast::DoRule>(&on.rule_entries.back().rules.front().get());
    ASSERT_NE(stack_rule, nullptr);
    EXPECT_EQ(stack_rule->action.text, "stack");
    ASSERT_EQ(stack_rule->arguments.size(), 2);
    EXPECT_EQ(stack_rule->arguments[0].symbol.text, "DO_on_8");

    const auto on_table = kr::policy::dl::parser::parse_module_ast(kr::policy::dl::ModuleFactory::create_on_table_bonet_et_al_icaps2024_description());
    EXPECT_EQ(on_table.name.text, "on-table");
    ASSERT_EQ(on_table.arguments.size(), 1);
    const auto* x_argument = boost::get<kr::policy::dl::ast::Argument<kr::dl::ConceptTag>>(&on_table.arguments.front().get());
    ASSERT_NE(x_argument, nullptr);
    EXPECT_EQ(x_argument->symbol.text, "X");
    const auto* putdown_rule = boost::get<kr::policy::dl::ast::DoRule>(&on_table.rule_entries.back().rules.front().get());
    ASSERT_NE(putdown_rule, nullptr);
    EXPECT_EQ(putdown_rule->action.text, "putdown");

    const auto tower = kr::policy::dl::parser::parse_module_ast(kr::policy::dl::ModuleFactory::create_tower_bonet_et_al_icaps2024_description());
    EXPECT_EQ(tower.name.text, "tower");
    EXPECT_EQ(tower.arguments.size(), 2);
    EXPECT_EQ(tower.rule_entries.size(), 4);
    const auto* tower_call = boost::get<kr::policy::dl::ast::CallRule>(&tower.rule_entries[2].rules.front().get());
    ASSERT_NE(tower_call, nullptr);
    EXPECT_EQ(tower_call->callee.text, "on");
    ASSERT_EQ(tower_call->arguments.size(), 2);
    EXPECT_EQ(tower_call->arguments[1].symbol.text, "W");

    const auto blocks = kr::policy::dl::parser::parse_module_ast(kr::policy::dl::ModuleFactory::create_blocks_bonet_et_al_icaps2024_description());
    EXPECT_EQ(blocks.name.text, "blocks");
    EXPECT_EQ(blocks.arguments.size(), 1);
    EXPECT_EQ(blocks.rule_entries.size(), 2);
    const auto* blocks_call = boost::get<kr::policy::dl::ast::CallRule>(&blocks.rule_entries[1].rules.front().get());
    ASSERT_NE(blocks_call, nullptr);
    EXPECT_EQ(blocks_call->callee.text, "tower");

    const auto program = kr::policy::dl::parser::parse_program_ast(kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_program_description());
    EXPECT_EQ(program.entry.text, "root");
    ASSERT_EQ(program.modules.size(), 5);
    EXPECT_EQ(program.modules[0].name.text, "root");
    const auto* root_call = boost::get<kr::policy::dl::ast::CallRule>(&program.modules[0].rule_entries.front().rules.front().get());
    ASSERT_NE(root_call, nullptr);
    EXPECT_EQ(root_call->callee.text, "blocks");
}

TEST(RunirTests, PolicyModuleParserLowersPaperFactoryDescriptionsAgainstBlocksworld)
{
    const auto domain = benchmark_path("classical/profiling/blocksworld-large-simple/domain.pddl");
    const auto task_file = benchmark_path("classical/profiling/blocksworld-large-simple/p-300-4.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto modules = kr::policy::dl::parse_modules(kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_descriptions(),
                                                        planning_task.domain().domain(),
                                                        *repository);
    const auto suite = load_fixture_json("kr/policy/dl/module_factory.json");
    const auto& suite_object = ygg::common::as_object(suite, "suite");
    const auto& cases = ygg::common::as_array(ygg::common::require_member(suite_object, "modules", "suite"), "suite.modules");
    ASSERT_EQ(modules.size(), cases.size());
    for (std::size_t i = 0; i < modules.size(); ++i)
    {
        const auto& expected = ygg::common::as_object(cases[i], "module");
        const auto module_ = modules[i];
        EXPECT_EQ(module_.symbol().name(), ygg::common::as_string(expected, "name", "module"));
        EXPECT_EQ(module_.features<kr::dl::ConceptTag>().size(), ygg::common::as_size(expected, "concept_features", "module"));
        EXPECT_EQ(module_.features<kr::dl::RoleTag>().size(), ygg::common::as_size(expected, "role_features", "module"));
        EXPECT_EQ(module_.features<kr::dl::BooleanTag>().size(), ygg::common::as_size(expected, "boolean_features", "module"));
        EXPECT_EQ(module_.features<kr::dl::NumericalTag>().size(), ygg::common::as_size(expected, "numerical_features", "module"));
        EXPECT_EQ(module_.memory_transitions().size(), ygg::common::as_size(expected, "transitions", "module"));
        EXPECT_EQ(kr::policy::syntactic_complexity(module_), ygg::common::as_size(expected, "syntactic_complexity", "module"));
    }

    const auto program = kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_program(planning_task.domain().domain(), *repository);
    const auto& expected_program = ygg::common::as_object(ygg::common::require_member(suite_object, "program", "suite"), "suite.program");
    EXPECT_EQ(program.entry_mod().symbol().name(), ygg::common::as_string(expected_program, "entry", "program"));
    const auto& expected_modules = ygg::common::as_array(ygg::common::require_member(expected_program, "modules", "program"), "program.modules");
    ASSERT_EQ(program.modules().size(), expected_modules.size());
    for (std::size_t i = 0; i < expected_modules.size(); ++i)
        EXPECT_EQ(program.modules()[i].symbol().name(), ygg::common::as_string(expected_modules[i], "program.module"));
    EXPECT_EQ(kr::policy::syntactic_complexity(program), ygg::common::as_size(expected_program, "syntactic_complexity", "program"));
}

TEST(RunirTests, PolicyModuleFormatterRoundTripsPaperFactoryDescriptions)
{
    const auto domain = benchmark_path("classical/profiling/blocksworld-large-simple/domain.pddl");
    const auto task_file = benchmark_path("classical/profiling/blocksworld-large-simple/p-300-4.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto modules = kr::policy::dl::parse_modules(kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_descriptions(),
                                                        planning_task.domain().domain(),
                                                        *repository);
    ASSERT_EQ(modules.size(), 4);

    for (const auto module_ : modules)
    {
        const auto formatted = fmt::format("{}", module_);
        try
        {
            const auto reparsed = kr::policy::dl::parse_module(formatted, planning_task.domain().domain(), *repository);
            EXPECT_EQ(reparsed.symbol().name(), module_.symbol().name());
            EXPECT_EQ(reparsed.memory_states().size(), module_.memory_states().size());
            EXPECT_EQ(reparsed.memory_transitions().size(), module_.memory_transitions().size());
            EXPECT_EQ(reparsed.arguments<kr::dl::ConceptTag>().size(), module_.arguments<kr::dl::ConceptTag>().size());
            EXPECT_EQ(reparsed.arguments<kr::dl::RoleTag>().size(), module_.arguments<kr::dl::RoleTag>().size());
            EXPECT_EQ(reparsed.arguments<kr::dl::BooleanTag>().size(), module_.arguments<kr::dl::BooleanTag>().size());
            EXPECT_EQ(reparsed.arguments<kr::dl::NumericalTag>().size(), module_.arguments<kr::dl::NumericalTag>().size());
        }
        catch (const std::exception& err)
        {
            FAIL() << "Failed to reparse formatted module " << module_.symbol().name() << ": " << err.what() << "\n" << formatted;
        }
    }

    const auto program = kr::policy::dl::ModuleFactory::create_bonet_et_al_icaps2024_program(planning_task.domain().domain(), *repository);
    const auto formatted_program = fmt::format("{}", program);
    EXPECT_NE(formatted_program.find(formatter_fragment("module_factory_control")), std::string::npos) << formatted_program;
    const auto reparsed_program = kr::policy::dl::parse_program(formatted_program, planning_task.domain().domain(), *repository);
    EXPECT_EQ(reparsed_program.entry_mod().symbol().name(), program.entry_mod().symbol().name());
    EXPECT_EQ(reparsed_program.modules().size(), program.modules().size());
}

TEST(RunirTests, PolicyModuleFormatterPreservesOrderedDeclarations)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto seed = read_fixture("kr/policy/executor/module_formatter_preserves_ordered_declarations/seed.module");
    const auto target = read_fixture("kr/policy/executor/module_formatter_preserves_ordered_declarations/target.module");

    kr::policy::dl::parse_module(seed, planning_task.domain().domain(), *repository);
    const auto module_ = kr::policy::dl::parse_module(target, planning_task.domain().domain(), *repository);

    const auto arguments = module_.arguments<kr::dl::ConceptTag>();
    ASSERT_EQ(arguments.size(), 2);
    EXPECT_EQ(arguments[0].name(), "Y");
    EXPECT_EQ(arguments[1].name(), "X");

    const auto registers = module_.registers<kr::dl::ConceptTag>();
    ASSERT_EQ(registers.size(), 2);
    EXPECT_EQ(registers[0].name(), "RY");
    EXPECT_EQ(registers[1].name(), "RX");

    const auto formatted = fmt::format("{}", module_);
    auto reparsed_dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto reparsed_repository = std::make_shared<kr::policy::Repository>(reparsed_dl_repository);
    const auto reparsed = kr::policy::dl::parse_module(formatted, planning_task.domain().domain(), *reparsed_repository);
    EXPECT_EQ(fmt::format("{}", reparsed), formatted);
    EXPECT_EQ(reparsed.arguments<kr::dl::ConceptTag>()[0].name(), "Y");
    EXPECT_EQ(reparsed.registers<kr::dl::ConceptTag>()[0].name(), "RY");
}

TEST(RunirTests, PolicyModuleFormatterEscapesQuotedStringContents)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto description = read_fixture("kr/policy/executor/module_formatter_escapes_quoted_string_contents/description.module");

    const auto module_ = kr::policy::dl::parse_module(description, planning_task.domain().domain(), *repository);
    const auto formatted = fmt::format("{}", module_);
    EXPECT_NE(formatted.find("(:symbol entry)"), std::string::npos) << formatted;
    EXPECT_EQ(formatted.find(std::string(":") + "description"), std::string::npos) << formatted;

    const auto reparsed = kr::policy::dl::parse_module(formatted, planning_task.domain().domain(), *repository);
    EXPECT_EQ(reparsed.symbol().name(), module_.symbol().name());
    EXPECT_EQ(fmt::format("{}", reparsed), formatted);
}

TEST(RunirTests, PolicyModuleFormatterOmitsEmptyNestedRuleMetadata)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto description = read_fixture("kr/policy/executor/module_formatter_omits_empty_nested_rule_metadata/description.module");

    const auto module_ = kr::policy::dl::parse_module(description, planning_task.domain().domain(), *repository);
    const auto formatted = fmt::format("{}", module_);

    EXPECT_EQ(formatted.find("(:symbol )"), std::string::npos) << formatted;
    EXPECT_EQ(formatted.find(formatter_fragment("empty_nested_do_symbol")), std::string::npos) << formatted;
    EXPECT_EQ(formatted.find(std::string(":") + "description"), std::string::npos) << formatted;
    EXPECT_NE(formatted.find(formatter_fragment("concept_declaration")), std::string::npos) << formatted;
    EXPECT_NE(formatted.find(formatter_fragment("rule_declaration")), std::string::npos) << formatted;
    EXPECT_NE(formatted.find("(:arguments Any Any)"), std::string::npos) << formatted;

    const auto reparsed = kr::policy::dl::parse_module(formatted, planning_task.domain().domain(), *repository);
    EXPECT_EQ(fmt::format("{}", reparsed), formatted);
}

TEST(RunirTests, PolicyModuleParserLowersSupportedTransitions)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto description = read_fixture("kr/policy/executor/module_parser_lowers_supported_transitions/description.module");

    const auto module_ = kr::policy::dl::parse_module(description, planning_task.domain().domain(), *repository);
    ASSERT_EQ(module_.memory_transitions().size(), 3);

    const auto load_rules = module_.memory_transitions()[0];
    ASSERT_EQ(load_rules.size(), 1);
    EXPECT_EQ(load_rules[0].symbol(), "load-edge");
    EXPECT_TRUE(std::visit(
        [](auto rule)
        {
            using View = std::decay_t<decltype(rule)>;
            using Expected = urd::index_view<kr::policy::Rule<kr::policy::LoadTag<kr::dl::ConceptTag>>, kr::policy::Repository>;
            if constexpr (std::same_as<View, Expected>)
                return ygg::uint_t(rule.slot().identifier().value) == 0 && rule.conditions().size() == 1;
            else
                return false;
        },
        load_rules[0].variant()));

    const auto sketch_rules = module_.memory_transitions()[1];
    ASSERT_EQ(sketch_rules.size(), 1);

    const auto do_rules = module_.memory_transitions()[2];
    ASSERT_EQ(do_rules.size(), 1);
    EXPECT_TRUE(std::visit(
        [](auto rule)
        {
            using View = std::decay_t<decltype(rule)>;
            using Expected = urd::index_view<kr::policy::Rule<kr::policy::DoTag>, kr::policy::Repository>;
            if constexpr (std::same_as<View, Expected>)
                return rule.action_name() == "pick" && rule.arguments().size() == 3 && rule.effects().size() == 1;
            else
                return false;
        },
        do_rules[0].variant()));
}

TEST(RunirTests, PolicyBindingRulesParseEffectsAndRoundTrip)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    for (const auto* keyword : { "load", "choose" })
        for (const auto* category : { "concept", "role" })
        {
            const auto description = [&](const std::string& feature, const std::string& reg_category, const std::string& effects)
            {
                return fmt::format(R"((:module (:symbol bindings) (:arguments) (:registers (:{} r)) (:entry m0) (:memory m0 m1)
                    (:features (:{} (:symbol F) (:expression {}))
                               (:boolean (:symbol b) (:expression (b_nonempty (c_top))))
                               (:numerical (:symbol n) (:expression (n_count (c_top)))))
                    (:rules (:rule (:symbol bind) (:expression (:source-memory m0) (:target-memory m1)
                        (:{} (:conditions (positive b)) (:{} {}) (:register (:{} r)) {}))))))",
                                   category,
                                   category,
                                   std::string(category) == "concept" ? "(c_top)" : "(r_universal)",
                                   keyword,
                                   category,
                                   feature,
                                   reg_category,
                                   effects);
            };
            const auto parse = [&](const std::string& text) { return kr::policy::dl::parse_module(text, planning_domain.domain(), *repository); };

            for (const auto* effects : { "", "(:effects)", "(:effects (unchanged n) (positive b) (unchanged n))" })
            {
                SCOPED_TRACE(fmt::format("{} {} {}", keyword, category, effects));
                const auto module_ = parse(description("F", category, effects));
                const auto expected_effects = std::string(effects).find("unchanged") == std::string::npos ? 0U : 2U;
                const auto rules = module_.memory_transitions()[0];
                ASSERT_EQ(rules.size(), 1U);
                std::visit(
                    [&](auto rule)
                    {
                        using R = decltype(rule);
                        if constexpr (kr::policy::BindingRuleView<R>)
                        {
                            EXPECT_EQ(kr::policy::ChooseRuleView<R>, std::string(keyword) == "choose");
                            EXPECT_EQ(std::visit([](auto concrete) { return concrete.symbol(); }, rule.feature().variant()), "F");
                            EXPECT_EQ(rule.slot().name(), "r");
                            EXPECT_EQ(rule.effects().size(), expected_effects);
                            auto data = runir::tests::copy_fields(*rule.context()[rule.index()]);
                            EXPECT_TRUE(kr::policy::is_canonical(data));
                            urd::clear_fields(data);
                            EXPECT_TRUE(data.effects.empty());
                        }
                        else
                            FAIL() << "Expected a binding rule";
                    },
                    rules[0].variant());
                const auto formatted = fmt::format("{}", module_);
                EXPECT_EQ(formatted.find("(:effects") != std::string::npos, expected_effects != 0U);
                EXPECT_EQ(parse(formatted).index(), module_.index());
                EXPECT_EQ(fmt::format("{}", parse(formatted)), formatted);
            }

            EXPECT_THROW(parse(description("missing", category, "")), kr::UndefinedSymbolError);
            EXPECT_THROW(parse(description("F", category, "(:effects (unchanged missing))")), kr::UndefinedSymbolError);
            EXPECT_THROW(parse(description("F", category, "(:effects (increases b))")), kr::UndefinedSymbolError);
            EXPECT_THROW(parse(description("F", std::string(category) == "concept" ? "role" : "concept", "")), ygg::diagnostics::ParseError);
        }
}

TEST(RunirTests, PolicyModuleParserLowersDlConceptAndRoleExpressions)
{
    const auto domain = benchmark_path("classical/tests/gripper/domain.pddl");
    const auto task_file = benchmark_path("classical/tests/gripper/test-1.pddl");
    const auto planning_task = tyr::formalism::Parser(domain).parse_task(task_file);

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_task.repository());

    const auto concept_argument =
        kr::policy::dl::parse_concept(read_fixture("kr/policy/executor/module_parser_lowers_dl_concept_and_role_expressions/case_1.dsl"),
                                       planning_task.domain().domain(),
                                       *dl_repository);
    EXPECT_TRUE(std::visit(
        [](auto child)
        {
            using View = std::decay_t<decltype(child)>;
            using Expected = urd::index_view<kr::dl::Concept<kr::dl::SemanticFamily, kr::dl::ArgumentTag<kr::dl::ConceptTag>>, kr::dl::ConstructorRepository>;
            if constexpr (std::same_as<View, Expected>)
                return ygg::uint_t(child.argument().identifier().value) == 0;
            else
                return false;
        },
        concept_argument.variant()));

    const auto concept_register =
        kr::policy::dl::parse_concept(read_fixture("kr/policy/executor/module_parser_lowers_dl_concept_and_role_expressions/case_2.dsl"),
                                       planning_task.domain().domain(),
                                       *dl_repository);
    EXPECT_TRUE(std::visit(
        [](auto child)
        {
            using View = std::decay_t<decltype(child)>;
            using Expected = urd::index_view<kr::dl::Concept<kr::dl::SemanticFamily, kr::dl::RegisterTag>, kr::dl::ConstructorRepository>;
            if constexpr (std::same_as<View, Expected>)
                return ygg::uint_t(child.slot().identifier().value) == 1;
            else
                return false;
        },
        concept_register.variant()));

    const auto role_argument =
        kr::policy::dl::parse_role(read_fixture("kr/policy/executor/module_parser_lowers_dl_concept_and_role_expressions/case_3.dsl"),
                                    planning_task.domain().domain(),
                                    *dl_repository);
    EXPECT_TRUE(std::visit(
        [](auto child)
        {
            using View = std::decay_t<decltype(child)>;
            using Expected = urd::index_view<kr::dl::Role<kr::dl::SemanticFamily, kr::dl::ArgumentTag<kr::dl::RoleTag>>, kr::dl::ConstructorRepository>;
            if constexpr (std::same_as<View, Expected>)
                return ygg::uint_t(child.argument().identifier().value) == 0;
            else
                return false;
        },
        role_argument.variant()));

    EXPECT_NO_THROW(kr::policy::dl::parse_concept(read_fixture("kr/policy/executor/module_parser_lowers_dl_concept_and_role_expressions/case_4.dsl"),
                                                   planning_task.domain().domain(),
                                                   *dl_repository));
    EXPECT_NO_THROW(kr::policy::dl::parse_role(read_fixture("kr/policy/executor/module_parser_lowers_dl_concept_and_role_expressions/case_5.dsl"),
                                                planning_task.domain().domain(),
                                                *dl_repository));
    EXPECT_NO_THROW(kr::policy::dl::parse_boolean(read_fixture("kr/policy/executor/module_parser_lowers_dl_concept_and_role_expressions/case_6.dsl"),
                                                   planning_task.domain().domain(),
                                                   *dl_repository));
    EXPECT_NO_THROW(kr::policy::dl::parse_numerical(read_fixture("kr/policy/executor/module_parser_lowers_dl_concept_and_role_expressions/case_7.dsl"),
                                                     planning_task.domain().domain(),
                                                     *dl_repository));
}

TEST(RunirTests, RejectsUnknownModuleFactorySpecification)
{
    EXPECT_THROW(
        try {
            static_cast<void>(kr::policy::dl::ModuleFactory::create_description(static_cast<kr::policy::dl::ModuleSpecification>(255)));
        } catch (const std::runtime_error& error) {
            EXPECT_STREQ(error.what(), "Unknown module specification: 255.");
            throw;
        },
        std::runtime_error);
}

TEST(RunirTests, FranceEtAlAaai2021ModuleFactoriesParse)
{
    struct Case
    {
        std::string_view domain;
        kr::policy::dl::ModuleSpecification specification;
    };

    const Case cases[] {
        { "classical/tests/gripper/domain.pddl", kr::policy::dl::ModuleSpecification::GRIPPER_FRANCE_ET_AL_AAAI2021 },
        { "classical/tests/blocks_3/domain.pddl", kr::policy::dl::ModuleSpecification::BLOCKS3OPS_FRANCE_ET_AL_AAAI2021 },
        { "classical/tests/spanner/domain.pddl", kr::policy::dl::ModuleSpecification::SPANNER_FRANCE_ET_AL_AAAI2021 },
        { "classical/tests/delivery/domain.pddl", kr::policy::dl::ModuleSpecification::DELIVERY_FRANCE_ET_AL_AAAI2021 },
    };

    for (const auto& test_case : cases)
    {
        SCOPED_TRACE(test_case.domain);
        const auto planning_domain = tyr::formalism::Parser(benchmark_path(test_case.domain)).domain();
        auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
        auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
        const auto module_ = kr::policy::dl::ModuleFactory::create(test_case.specification, planning_domain.domain(), *repository);

        EXPECT_EQ(repository->template size<kr::policy::Module>(), 1);
        EXPECT_EQ(module_.memory_states().size(), 1);
        const auto formatted = fmt::format("{}", module_);
        EXPECT_EQ(fmt::format("{}", kr::policy::dl::parse_module(formatted, planning_domain.domain(), *repository)), formatted);
    }
}

TEST(RunirTests, PolicyModuleFactoryCreatesEmptyModule)
{
    const auto planning_domain = tyr::formalism::Parser(benchmark_path("classical/profiling/blocksworld-large-simple/domain.pddl")).domain();

    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(planning_domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);

    const auto empty = kr::policy::dl::ModuleFactory::create_empty(*repository);
    EXPECT_EQ(empty.symbol().name(), "empty");
    EXPECT_EQ(empty.entry_memory_state().name(), "m0");
    EXPECT_EQ(empty.memory_states().size(), 1);
    EXPECT_EQ(kr::policy::syntactic_complexity(empty), 0);

    const auto description = kr::policy::dl::ModuleFactory::create_empty_description();
    const auto reparsed = kr::policy::dl::parse_module(description, planning_domain.domain(), *repository);
    EXPECT_EQ(reparsed.symbol().name(), empty.symbol().name());
    EXPECT_EQ(reparsed.entry_memory_state().name(), empty.entry_memory_state().name());
    EXPECT_EQ(reparsed.memory_states().size(), empty.memory_states().size());
    EXPECT_EQ(kr::policy::syntactic_complexity(reparsed), 0);
}

TEST(RunirTests, PolicyChooseOrderRoundTrip)
{
    const auto domain = tyr::formalism::Parser(benchmark_path("classical/tests/gripper/domain.pddl")).domain();
    auto dl_repository = std::make_shared<kr::dl::ConstructorRepository>(domain.repository());
    auto repository = std::make_shared<kr::policy::Repository>(dl_repository);
    for (const auto* category : { "concept", "role" })
    {
        const auto source = [&](const char* order)
        {
            return fmt::format(R"((:module (:symbol ranked) (:arguments) (:registers (:{} selected))
              (:entry a) (:memory a b)
              (:features (:{} (:symbol candidates) (:expression {}))
                (:boolean (:symbol flag) (:expression (b_nonempty (c_top))))
                (:numerical (:symbol score) (:expression (n_add (n_const 1) (n_const 2)))))
              (:rules (:rule (:symbol select) (:expression (:source-memory a) (:target-memory b)
                (:choose (:conditions) (:{} candidates) (:register (:{} selected)) {}))))))",
                               category,
                               category,
                               std::string(category) == "concept" ? "(c_top)" : "(r_universal)",
                               category,
                               category,
                               order);
        };
        const auto parse = [&](const std::string& text) { return kr::policy::dl::parse_module(text, domain.domain(), *repository); };
        const auto module_ = parse(source("(:order (max flag) (min score) (max flag))"));
        EXPECT_EQ(parse(fmt::format("{}", module_)), module_);
        std::visit(
            [&](auto rule)
            {
                if constexpr (kr::policy::ChooseRuleView<decltype(rule)>)
                {
                    ASSERT_EQ(rule.order().size(), 3U);
                    EXPECT_EQ(rule.order()[0].direction(), kr::policy::OrderDirection::MAX);
                    auto bytes = cista::serialize(*rule.context()[rule.index()]);
                    using Data = std::remove_cvref_t<decltype(*rule.context()[rule.index()])>;
                    const auto* decoded = cista::deserialize<Data>(bytes);
                    EXPECT_EQ(decoded->order.size(), 3U);
                    EXPECT_EQ(decoded->order[1], rule.order()[1].index());
                    EXPECT_EQ(decoded->order[0], decoded->order[2]);
                    const auto term = rule.order()[1];
                    const auto& term_data = *term.context()[term.index()];
                    auto term_bytes = cista::serialize(term_data);
                    const auto* decoded_term = cista::deserialize<urd::data<kr::policy::OrderTerm>>(term_bytes);
                    EXPECT_TRUE(urd::EqualTo<urd::data<kr::policy::OrderTerm>> {}(*decoded_term, term_data));
                    EXPECT_EQ(decoded_term->direction, kr::policy::OrderDirection::MIN);
                    EXPECT_TRUE(urd::EqualTo<Data> {}(*decoded, *rule.context()[rule.index()]));
                }
            },
            module_.memory_transitions()[0][0].variant());
        EXPECT_ANY_THROW(parse(source("(:order (min candidates))")));
        EXPECT_ANY_THROW(parse(source("(:order (min missing))")));
        EXPECT_ANY_THROW(parse(source("(:order (ascending score))")));
        auto load = source("(:order (min score))");
        load.replace(load.find(":choose"), 7, ":load");
        EXPECT_ANY_THROW(parse(load));
    }
}

}  // namespace runir::tests
