// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/policy/module_fixtures.hpp"
#include "planning_fixtures.hpp"
#include "record_copy.hpp"

#include <algorithm>
#include <cista/serialization.h>
#include <gtest/gtest.h>
#include <optional>
#include <runir/kr/policy/semantics/execution_repository.hpp>
#include <runir/kr/policy/semantics/execution_data.hpp>
#include <runir/kr/policy/semantics/execution_view.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/task_context.hpp>
#include <string>
#include <tyr/planning/successors/successor_generator.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <urd/elements/flat_containers.hpp>

namespace runir::tests
{

namespace
{

template<typename T>
void expect_cista_round_trip(const T& value)
{
    auto bytes = cista::serialize(value);
    const auto* decoded = cista::deserialize<T>(bytes);
    EXPECT_EQ(value, *decoded);
}

void expect_control_records_round_trip()
{
    auto builder = kr::policy::ControlBuilder();
    {
        auto data = builder.template scratch<kr::policy::ModuleState>();
        urd::assign(data->mod, urd::index<kr::policy::Module>(1));
        urd::assign(data->memory_state, urd::index<kr::policy::MemoryState>(2));
        urd::assign(data->registers, urd::index<kr::description_logic::semantics::RegisterValues>(3));
        urd::assign(data->arguments, urd::index<kr::description_logic::semantics::CallArguments>(4));
        expect_cista_round_trip(*data);
    }
    {
        auto data = builder.template scratch<kr::policy::CallStack>();
        urd::assign(data->module_state, urd::index<kr::policy::ModuleState>(6));
        urd::assign(data->rule, urd::index<kr::policy::Rule<kr::policy::CallTag>>(8));
        urd::assign(data->values, urd::index<kr::description_logic::semantics::CallArguments>(9));
        expect_cista_round_trip(*data);
        data->caller = urd::index<kr::policy::CallStack>(7);
        expect_cista_round_trip(*data);
    }
}

template<tyr::TaskKind Kind>
void expect_execution_records_round_trip()
{
    auto builder = kr::policy::ExecutionBuilder<Kind>();
    {
        auto data = builder.template scratch<kr::policy::ProgramState<Kind>>();
        urd::assign(data->state, urd::index<tyr::planning::State<Kind>>(5));
        urd::assign(data->module_state, urd::index<kr::policy::ModuleState>(6));
        expect_cista_round_trip(*data);
        data->call_stack = urd::index<kr::policy::CallStack>(9);
        expect_cista_round_trip(*data);
    }
    {
        // A scratch record drawn again starts empty.
        auto data = builder.template scratch<kr::policy::ProgramState<Kind>>();
        EXPECT_EQ(data->module_state, urd::index<kr::policy::ModuleState>());
        EXPECT_FALSE(data->call_stack);
    }
}

}  // namespace

TEST(RunirTests, PolicyExecutionRecordsAreCistaCompatible)
{
    auto description_logic_builder = kr::description_logic::semantics::Builder();
    {
        auto data = description_logic_builder.scratch<kr::description_logic::semantics::RegisterValues>();
        for (const auto relation : { 3, 4, 5, 6 })
            data->values.push_back(kr::description_logic::semantics::RelationIdentifier(relation));
        expect_cista_round_trip(*data);
    }
    {
        auto data = description_logic_builder.scratch<kr::description_logic::semantics::CallArguments>();
        data->relation_arguments.push_back(kr::description_logic::semantics::RelationIdentifier(1));
        data->relation_arguments.push_back(kr::description_logic::semantics::RelationIdentifier(2));
        data->boolean_arguments.push_back(urd::index<kr::description_logic::semantics::Denotation<runir::kr::features::BooleanTag>>(3));
        data->numerical_arguments.push_back(urd::index<kr::description_logic::semantics::Denotation<runir::kr::features::NumericalTag>>(4));
        expect_cista_round_trip(*data);
    }
    expect_control_records_round_trip();
    expect_execution_records_round_trip<tyr::GroundTag>();
    expect_execution_records_round_trip<tyr::LiftedTag>();
}

}  // namespace runir::tests
