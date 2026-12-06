// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "module_fixtures.hpp"
#include "planning_fixtures.hpp"
#include "record_copy.hpp"

#include <algorithm>
#include <cista/serialization.h>
#include <gtest/gtest.h>
#include <optional>
#include <runir/kr/ps/execution_repository.hpp>
#include <runir/kr/ps/ext/execution_data.hpp>
#include <runir/kr/ps/ext/execution_view.hpp>
#include <runir/kr/ps/ext/repository.hpp>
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
    auto builder = kr::ps::ext::ControlBuilder();
    {
        auto data = builder.template scratch<kr::ps::ext::ModuleState>();
        urd::assign(data->mod, urd::index<kr::ps::ext::Module>(1));
        urd::assign(data->memory_state, urd::index<kr::ps::MemoryState<kr::ExtFamilyTag>>(2));
        urd::assign(data->registers, urd::index<kr::dl::semantics::RegisterValues>(3));
        urd::assign(data->arguments, urd::index<kr::dl::semantics::CallArguments>(4));
        expect_cista_round_trip(*data);
    }
    {
        auto data = builder.template scratch<kr::ps::ext::CallStack>();
        urd::assign(data->module_state, urd::index<kr::ps::ext::ModuleState>(6));
        expect_cista_round_trip(*data);
        data->caller = urd::index<kr::ps::ext::CallStack>(7);
        expect_cista_round_trip(*data);
    }
}

template<tyr::TaskKind Kind>
void expect_execution_records_round_trip()
{
    auto builder = kr::ps::ext::ExecutionBuilder<Kind>();
    {
        auto data = builder.template scratch<kr::ps::ext::ProgramState<Kind>>();
        urd::assign(data->state, urd::index<tyr::planning::State<Kind>>(5));
        urd::assign(data->module_state, urd::index<kr::ps::ext::ModuleState>(6));
        expect_cista_round_trip(*data);
        data->call_stack = urd::index<kr::ps::ext::CallStack>(9);
        expect_cista_round_trip(*data);
    }
    {
        // A scratch record drawn again starts empty.
        auto data = builder.template scratch<kr::ps::ext::ProgramState<Kind>>();
        EXPECT_EQ(data->module_state, urd::index<kr::ps::ext::ModuleState>());
        EXPECT_FALSE(data->call_stack);
    }
}

}  // namespace

TEST(RunirTests, ExtExecutionRecordsAreCistaCompatible)
{
    auto dl_builder = kr::dl::semantics::Builder();
    {
        auto data = dl_builder.scratch<kr::dl::semantics::RegisterValues>();
        data->concept_values.resize(6);
        data->role_values.resize(7);
        data->concept_values[0] = urd::index<tyr::formalism::Object>(3);
        auto& role = data->role_values[0].emplace();
        role.first = urd::index<tyr::formalism::Object>(4);
        role.second = urd::index<tyr::formalism::Object>(5);
        data->concept_values[5] = urd::index<tyr::formalism::Object>(6);
        data->role_values[6] = role;
        expect_cista_round_trip(*data);
    }
    {
        auto data = dl_builder.scratch<kr::dl::semantics::CallArguments>();
        data->concept_arguments.push_back(urd::index<kr::dl::semantics::Denotation<kr::dl::ConceptTag>>(1));
        data->role_arguments.push_back(urd::index<kr::dl::semantics::Denotation<kr::dl::RoleTag>>(2));
        data->boolean_arguments.push_back(urd::index<kr::dl::semantics::Denotation<kr::dl::BooleanTag>>(3));
        data->numerical_arguments.push_back(urd::index<kr::dl::semantics::Denotation<kr::dl::NumericalTag>>(4));
        expect_cista_round_trip(*data);
    }
    expect_control_records_round_trip();
    expect_execution_records_round_trip<tyr::GroundTag>();
    expect_execution_records_round_trip<tyr::LiftedTag>();
}

}  // namespace runir::tests
