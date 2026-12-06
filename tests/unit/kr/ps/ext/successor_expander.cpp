// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "successor_expander_fixtures.hpp"

#include <gtest/gtest.h>
#include <ranges>
#include <runir/kr/ps/ext/detail/successor_expander_impl.hpp>
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>

namespace runir::tests
{

namespace
{

struct UnrelatedExecutionStorage
{
};

struct MissingStoreStorage : kr::ps::ext::InternedExecutionStorage<tyr::GroundTag>
{
    using InternedExecutionStorage::InternedExecutionStorage;
    template<typename... Args>
    void store(Args&&...) = delete;
};

struct WrongRetainStorage : kr::ps::ext::InternedExecutionStorage<tyr::GroundTag>
{
    using InternedExecutionStorage::InternedExecutionStorage;
    [[nodiscard]] int retain(kr::ps::ext::ProgramStateView<tyr::GroundTag>) const noexcept;
};

template<typename Storage, tyr::TaskKind Kind, bool Expected>
constexpr bool execution_storage_constraints_match =
    (kr::ps::ext::ExecutionStorageConcept<Storage, Kind> == Expected)
    && ((requires {
            sizeof(kr::ps::RuleEvaluationContext<kr::ExtFamilyTag,
                                                 Kind,
                                                 Storage,
                                                 tyr::planning::SharedStateBuilderView<Kind>,
                                                 kr::dl::semantics::FullEvaluationPolicy<Kind>>);
        }) == Expected) && ((requires { typename kr::ps::ext::SuccessorExpander<Kind, Storage>; }) == Expected);

static_assert(execution_storage_constraints_match<kr::ps::ext::InternedExecutionStorage<tyr::GroundTag>, tyr::GroundTag, true>);
static_assert(execution_storage_constraints_match<kr::ps::ext::InternedExecutionStorage<tyr::LiftedTag>, tyr::LiftedTag, true>);
static_assert(execution_storage_constraints_match<kr::ps::ext::TransientExecutionStorage<tyr::GroundTag>, tyr::GroundTag, true>);
static_assert(execution_storage_constraints_match<kr::ps::ext::TransientExecutionStorage<tyr::LiftedTag>, tyr::LiftedTag, true>);
static_assert(execution_storage_constraints_match<kr::ps::ext::InternedExecutionStorage<tyr::GroundTag>, tyr::LiftedTag, false>);
static_assert(execution_storage_constraints_match<kr::ps::ext::InternedExecutionStorage<tyr::LiftedTag>, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<kr::ps::ext::TransientExecutionStorage<tyr::GroundTag>, tyr::LiftedTag, false>);
static_assert(execution_storage_constraints_match<kr::ps::ext::TransientExecutionStorage<tyr::LiftedTag>, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<int, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<UnrelatedExecutionStorage, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<MissingStoreStorage, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<WrongRetainStorage, tyr::GroundTag, false>);

static_assert(!kr::ps::ext::ExecutionStateViewConcept<kr::ps::ext::ProgramStateView<tyr::GroundTag>, int>);
static_assert(!kr::ps::ext::ExecutionStateViewConcept<kr::ps::ext::ProgramStateView<tyr::GroundTag>, kr::ps::ext::TransientExecutionStorage<tyr::GroundTag>>);
static_assert(
    !kr::ps::ext::ExecutionStateViewConcept<kr::ps::ext::ProgramStateBuilderView<tyr::GroundTag>, kr::ps::ext::InternedExecutionStorage<tyr::GroundTag>>);

static_assert(kr::ps::ext::ExecutionStateViewConcept<kr::ps::ext::ProgramStateView<tyr::GroundTag>, kr::ps::ext::InternedExecutionStorage<tyr::GroundTag>>);
static_assert(kr::ps::ext::ExecutionStateViewConcept<kr::ps::ext::ProgramStateView<tyr::LiftedTag>, kr::ps::ext::InternedExecutionStorage<tyr::LiftedTag>>);
static_assert(
    kr::ps::ext::ExecutionStateViewConcept<kr::ps::ext::ProgramStateBuilderView<tyr::GroundTag>, kr::ps::ext::TransientExecutionStorage<tyr::GroundTag>>);
static_assert(
    kr::ps::ext::ExecutionStateViewConcept<kr::ps::ext::ProgramStateBuilderView<tyr::LiftedTag>, kr::ps::ext::TransientExecutionStorage<tyr::LiftedTag>>);
static_assert(!kr::ps::ext::ExecutionStateViewConcept<int, kr::ps::ext::InternedExecutionStorage<tyr::GroundTag>>);
static_assert(!kr::ps::ext::ExecutionStateViewConcept<int, kr::ps::ext::InternedExecutionStorage<tyr::LiftedTag>>);
static_assert(!kr::ps::ext::ExecutionStateViewConcept<int, kr::ps::ext::TransientExecutionStorage<tyr::GroundTag>>);
static_assert(!kr::ps::ext::ExecutionStateViewConcept<int, kr::ps::ext::TransientExecutionStorage<tyr::LiftedTag>>);

static_assert(kr::ps::EmitConcept<bool (*)(kr::ps::ProgramStep<kr::ExtFamilyTag, tyr::GroundTag>), kr::ps::ProgramStep<kr::ExtFamilyTag, tyr::GroundTag>>);
static_assert(!kr::ps::EmitConcept<void (*)(kr::ps::ProgramStep<kr::ExtFamilyTag, tyr::GroundTag>), kr::ps::ProgramStep<kr::ExtFamilyTag, tyr::GroundTag>>);
static_assert(kr::ps::StopConcept<bool (*)()>);
static_assert(!kr::ps::StopConcept<void (*)()>);

// Indexed sources can be inspected by transient execution, but emission needs its builder views.
static_assert(
    []<typename State>()
    {
        using Storage = kr::ps::ext::TransientExecutionStorage<tyr::GroundTag>;
        using Context = kr::ps::RuleEvaluationContext<kr::ExtFamilyTag,
                                                      tyr::GroundTag,
                                                      Storage,
                                                      tyr::planning::SharedStateBuilderView<tyr::GroundTag>,
                                                      kr::dl::semantics::FullEvaluationPolicy<tyr::GroundTag>>;
        using Step = kr::ps::ProgramStep<kr::ExtFamilyTag, tyr::GroundTag, kr::ps::ext::StorageStoredState<Storage>>;
        return !requires(const kr::ps::ext::detail::ActionRuleEvaluator<tyr::GroundTag>& evaluator,
                         Context& context,
                         State state,
                         bool (*emit)(Step),
                         bool (*stop)()) { evaluator.emit(context, state, emit, stop); };
    }.template operator()<kr::ps::ext::ProgramStateView<tyr::GroundTag>>());

}  // namespace

TEST(RunirTests, ExtUnknownActionRejectedDuringPreparationGround)
{
    expect_unknown_action_rejected_during_preparation<tyr::GroundTag, kr::ps::ext::ActionTag>();
    expect_unknown_action_rejected_during_preparation<tyr::GroundTag, kr::ps::ext::DoTag>();
}

}  // namespace runir::tests
