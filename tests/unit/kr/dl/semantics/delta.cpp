// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "planning_fixtures.hpp"
#include "record_copy.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <filesystem>
#include <gtest/gtest.h>
#include <iterator>
#include <ranges>
#include <runir/datasets/successors.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/incremental/delta.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/ground/successor_generator.hpp>
#include <tyr/planning/successors/lifted/successor_generator.hpp>
#include <tyr/planning/tasks/ground/task.hpp>
#include <tyr/planning/tasks/lifted/task.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace runir::tests
{
namespace
{
using Delta = kr::dl::semantics::incremental::Delta;
using Object = urd::index<tyr::formalism::Object>;
using ConceptRegister = kr::dl::RegisterIdentifier<kr::dl::ConceptTag>;
using RoleRegister = kr::dl::RegisterIdentifier<kr::dl::RoleTag>;

template<typename Changes>
concept HasRegisterChanges = requires(Changes delta) {
    delta.added.concept_registers;
    delta.added.role_registers;
};

static_assert(HasRegisterChanges<kr::dl::semantics::incremental::Delta>);
static_assert(HasRegisterChanges<Delta>);

template<tyr::TaskKind Kind, tyr::formalism::FactKind Fact, typename State>
auto atoms(const State& state)
{
    auto result = urd::Store<urd::sequence<tyr::formalism::AtomView<tyr::GroundTag, Fact>>> {};
    for (const auto atom : state.template atoms<Fact>())
        result.push_back(atom);
    std::ranges::sort(result);
    return result;
}

template<typename Values>
auto difference(const Values& lhs, const Values& rhs)
{
    auto result = Values {};
    std::ranges::set_difference(lhs, rhs, std::back_inserter(result));
    return result;
}

auto capacities(const Delta& delta)
{
    return std::array { delta.added.fluent_atoms.capacity(),    delta.removed.fluent_atoms.capacity(),    delta.added.derived_atoms.capacity(),
                        delta.removed.derived_atoms.capacity(), delta.added.concept_registers.capacity(), delta.removed.concept_registers.capacity(),
                        delta.added.role_registers.capacity(),  delta.removed.role_registers.capacity() };
}

template<typename Side>
void expect_same_side(const Side& lhs, const Side& rhs)
{
    EXPECT_TRUE(std::ranges::is_permutation(lhs.fluent_atoms, rhs.fluent_atoms));
    EXPECT_TRUE(std::ranges::is_permutation(lhs.derived_atoms, rhs.derived_atoms));
    EXPECT_EQ(lhs.concept_registers, rhs.concept_registers);
    EXPECT_EQ(lhs.role_registers, rhs.role_registers);
}

template<tyr::TaskKind Kind>
void check_state_delta(tyr::planning::SharedStateBuilderView<Kind> source, tyr::planning::SharedStateBuilderView<Kind> target)
{
    auto delta = kr::dl::semantics::incremental::Delta {};
    auto source_builder = urd::builder<tyr::planning::State<Kind>, tyr::planning::StateRepository<Kind>>();
    source_builder.assign(source);
    auto target_builder = urd::builder<tyr::planning::State<Kind>, tyr::planning::StateRepository<Kind>>();
    target_builder.assign(target);
    const auto borrowed_source = urd::resolve(source_builder, source.context());
    const auto borrowed_target = urd::resolve(target_builder, target.context());
    delta.template assign<Kind>(borrowed_source, borrowed_target);
    EXPECT_FALSE(delta.empty());
    const auto expect_atoms = [&](const auto& before, const auto& after)
    {
        const auto before_fluent = atoms<Kind, tyr::formalism::FluentTag>(before);
        const auto after_fluent = atoms<Kind, tyr::formalism::FluentTag>(after);
        const auto before_derived = atoms<Kind, tyr::formalism::DerivedTag>(before);
        const auto after_derived = atoms<Kind, tyr::formalism::DerivedTag>(after);
        EXPECT_TRUE(std::ranges::is_permutation(delta.added.fluent_atoms, difference(after_fluent, before_fluent)));
        EXPECT_TRUE(std::ranges::is_permutation(delta.removed.fluent_atoms, difference(before_fluent, after_fluent)));
        EXPECT_TRUE(std::ranges::is_permutation(delta.added.derived_atoms, difference(after_derived, before_derived)));
        EXPECT_TRUE(std::ranges::is_permutation(delta.removed.derived_atoms, difference(before_derived, after_derived)));
    };
    expect_atoms(source, target);
    delta.reverse();
    expect_atoms(target, source);
    const auto capacities = [&]
    {
        return std::array { delta.added.fluent_atoms.capacity(),
                            delta.removed.fluent_atoms.capacity(),
                            delta.added.derived_atoms.capacity(),
                            delta.removed.derived_atoms.capacity() };
    };
    const auto reserved = capacities();
    delta.clear();
    EXPECT_TRUE(delta.empty());
    EXPECT_EQ(capacities(), reserved);
    delta.template assign<Kind>(target, source);
    expect_atoms(target, source);
    EXPECT_EQ(capacities(), reserved);
    const auto other_repository = tyr::planning::StateRepository<Kind>::create(std::make_shared<tyr::planning::Task<Kind>>(*source.context().task()));
    EXPECT_THROW(delta.template assign<Kind>(source, urd::resolve(source_builder, *other_repository)), std::invalid_argument);
    expect_atoms(target, source);
    delta.template assign<Kind>(source, source);
    EXPECT_TRUE(delta.empty());
}

template<tyr::TaskKind Kind>
void check_delta()
{
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "../../../../support/data/kr/dl/query";
    const auto search = [&]
    {
        if constexpr (std::same_as<Kind, tyr::GroundTag>)
            return make_ground_context(directory / "domain.pddl", directory / "task.pddl");
        else
            return make_lifted_context(directory / "domain.pddl", directory / "task.pddl");
    }();
    const auto initial = runir::datasets::initial_node(*search);
    const auto successors = runir::datasets::successor_nodes(*search, initial);
    ASSERT_FALSE(successors.empty());
    const auto& source = initial.state();
    const auto target = successors.front().state();
    const auto source_fluent = atoms<Kind, tyr::formalism::FluentTag>(source);
    const auto target_fluent = atoms<Kind, tyr::formalism::FluentTag>(target);
    const auto source_derived = atoms<Kind, tyr::formalism::DerivedTag>(source);
    const auto target_derived = atoms<Kind, tyr::formalism::DerivedTag>(target);
    ASSERT_FALSE((atoms<Kind, tyr::formalism::StaticTag>(source).empty()));
    ASSERT_FALSE(source_derived.empty());
    ASSERT_LT(target_derived.size(), source_derived.size());
    check_state_delta<Kind>(source, target);
    check_state_delta<Kind>(source, target);

    auto denotations = kr::dl::semantics::DenotationRepository(search->task->repository());
    auto source_registers = urd::data<kr::dl::semantics::RegisterValues> {};
    source_registers.concept_values.resize(3);
    source_registers.concept_values[0] = Object(0);
    source_registers.concept_values[1] = Object(1);
    source_registers.role_values.resize(3);
    source_registers.role_values[0] = cista::pair(Object(0), Object(1));
    source_registers.role_values[1] = cista::pair(Object(1), Object(2));
    source_registers.role_values[2] = cista::pair(Object(0), Object(2));
    auto target_registers = urd::data<kr::dl::semantics::RegisterValues> {};
    target_registers.concept_values.resize(4);
    target_registers.concept_values[0] = Object(1);
    target_registers.concept_values[2] = Object(2);
    target_registers.concept_values[3] = Object(0);
    target_registers.role_values.resize(2);
    target_registers.role_values[0] = source_registers.role_values[0];
    target_registers.role_values[1] = cista::pair(Object(2), Object(0));
    const auto source_register_view = urd::resolve(source_registers, denotations);
    const auto target_register_view = urd::resolve(target_registers, denotations);

    auto delta = Delta {};
    const auto registered_registers = denotations.insert(source_registers).first;
    delta.template assign<Kind>(source, registered_registers, source, registered_registers);
    EXPECT_TRUE(delta.empty());

    // Copied builders exercise the borrowed state path used by NONE and CHOICE search.
    auto source_builder = urd::builder<tyr::planning::State<Kind>, tyr::planning::StateRepository<Kind>>();
    source_builder.assign(source);
    auto target_builder = urd::builder<tyr::planning::State<Kind>, tyr::planning::StateRepository<Kind>>();
    target_builder.assign(target);
    const auto borrowed_source = urd::resolve(source_builder, *search->state_repository);
    const auto borrowed_target = urd::resolve(target_builder, *search->state_repository);
    const auto assign = [&] { delta.template assign<Kind>(borrowed_source, source_register_view, borrowed_target, target_register_view); };
    assign();
    EXPECT_FALSE(delta.empty());
    EXPECT_TRUE(std::ranges::is_permutation(delta.removed.fluent_atoms, difference(source_fluent, target_fluent)));
    EXPECT_TRUE(std::ranges::is_permutation(delta.added.fluent_atoms, difference(target_fluent, source_fluent)));
    EXPECT_TRUE(std::ranges::is_permutation(delta.removed.derived_atoms, difference(source_derived, target_derived)));
    EXPECT_TRUE(std::ranges::is_permutation(delta.added.derived_atoms, difference(target_derived, source_derived)));
    const auto object = [&](ygg::uint_t index) { return urd::resolve(Object(index), *search->task->repository()); };
    const auto removed_concepts = std::vector { std::pair(ConceptRegister(0), object(0)), std::pair(ConceptRegister(1), object(1)) };
    const auto added_concepts =
        std::vector { std::pair(ConceptRegister(0), object(1)), std::pair(ConceptRegister(2), object(2)), std::pair(ConceptRegister(3), object(0)) };
    const auto removed_roles =
        std::vector { std::pair(RoleRegister(1), std::pair(object(1), object(2))), std::pair(RoleRegister(2), std::pair(object(0), object(2))) };
    const auto added_roles = std::vector { std::pair(RoleRegister(1), std::pair(object(2), object(0))) };
    EXPECT_TRUE(std::ranges::equal(delta.removed.concept_registers, removed_concepts));
    EXPECT_TRUE(std::ranges::equal(delta.added.concept_registers, added_concepts));
    EXPECT_TRUE(std::ranges::equal(delta.removed.role_registers, removed_roles));
    EXPECT_TRUE(std::ranges::equal(delta.added.role_registers, added_roles));

    const auto original = delta;
    auto inverse = Delta {};
    inverse.template assign<Kind>(target, target_register_view, source, source_register_view);
    delta.reverse();
    expect_same_side(delta.added, inverse.added);
    expect_same_side(delta.removed, inverse.removed);
    delta.reverse();
    expect_same_side(delta.added, original.added);
    expect_same_side(delta.removed, original.removed);

    const auto reserved = capacities(delta);
    delta.clear();
    EXPECT_TRUE(delta.empty());
    EXPECT_EQ(capacities(delta), reserved);
    assign();
    EXPECT_EQ(capacities(delta), reserved);
    expect_same_side(delta.added, original.added);
    expect_same_side(delta.removed, original.removed);

    // Adding unassigned slots changes the register layout without changing feature inputs.
    auto resized_registers = runir::tests::copy_fields(source_registers);
    resized_registers.concept_values.resize(4);
    resized_registers.role_values.resize(4);
    delta.template assign<Kind>(source, source_register_view, source, urd::resolve(resized_registers, denotations));
    EXPECT_TRUE(delta.empty());
    EXPECT_TRUE(delta.added.concept_registers.empty());
    EXPECT_TRUE(delta.removed.concept_registers.empty());
    EXPECT_TRUE(delta.added.role_registers.empty());
    EXPECT_TRUE(delta.removed.role_registers.empty());
    EXPECT_TRUE(delta.added.fluent_atoms.empty());
    EXPECT_TRUE(delta.removed.fluent_atoms.empty());
    EXPECT_TRUE(delta.added.derived_atoms.empty());
    EXPECT_TRUE(delta.removed.derived_atoms.empty());

    // Delta values snapshot repository objects, not proxies into mutable register slots.
    assign();
    source_registers.concept_values[0] = Object(2);
    source_registers.role_values[1] = cista::pair(Object(0), Object(0));
    target_registers.concept_values[0] = Object(2);
    target_registers.role_values[1] = cista::pair(Object(1), Object(1));
    EXPECT_TRUE(std::ranges::equal(delta.removed.concept_registers, removed_concepts));
    EXPECT_TRUE(std::ranges::equal(delta.added.concept_registers, added_concepts));
    EXPECT_TRUE(std::ranges::equal(delta.removed.role_registers, removed_roles));
    EXPECT_TRUE(std::ranges::equal(delta.added.role_registers, added_roles));
}
}  // namespace

TEST(RunirKrDlSemanticsDelta, GroundInputsAreReversibleAndReuseStorage) { check_delta<tyr::GroundTag>(); }

TEST(RunirKrDlSemanticsDelta, LiftedInputsAreReversibleAndReuseStorage) { check_delta<tyr::LiftedTag>(); }

}  // namespace runir::tests
