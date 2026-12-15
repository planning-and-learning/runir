// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "successor_expander_fixtures.hpp"

#include <gtest/gtest.h>
#include <ranges>
#include "runir/kr/policy/semantics/successor_expander_impl.hpp"
#include <urd/repr/values/unordered_flat_set.hpp>
#include <urd/store.hpp>

namespace runir::tests
{

namespace
{

struct UnrelatedExecutionStorage
{
};

struct MissingStoreStorage : kr::policy::InternedExecutionStorage<tyr::GroundTag>
{
    using InternedExecutionStorage::InternedExecutionStorage;
    template<typename... Args>
    void store(Args&&...) = delete;
};

struct WrongRetainStorage : kr::policy::InternedExecutionStorage<tyr::GroundTag>
{
    using InternedExecutionStorage::InternedExecutionStorage;
    [[nodiscard]] int retain(kr::policy::ProgramStateView<tyr::GroundTag>) const noexcept;
};

template<typename Storage, tyr::TaskKind Kind, bool Expected>
constexpr bool execution_storage_constraints_match =
    (kr::policy::ExecutionStorageConcept<Storage, Kind> == Expected)
    && ((requires {
            sizeof(kr::policy::RuleEvaluationContext<Kind,
                                                 Storage,
                                                 tyr::planning::SharedStateBuilderView<Kind>,
                                                 kr::dl::semantics::FullEvaluationPolicy<Kind>>);
        }) == Expected) && ((requires { typename kr::policy::SuccessorExpander<Kind, Storage>; }) == Expected);

static_assert(execution_storage_constraints_match<kr::policy::InternedExecutionStorage<tyr::GroundTag>, tyr::GroundTag, true>);
static_assert(execution_storage_constraints_match<kr::policy::InternedExecutionStorage<tyr::LiftedTag>, tyr::LiftedTag, true>);
static_assert(execution_storage_constraints_match<kr::policy::TransientExecutionStorage<tyr::GroundTag>, tyr::GroundTag, true>);
static_assert(execution_storage_constraints_match<kr::policy::TransientExecutionStorage<tyr::LiftedTag>, tyr::LiftedTag, true>);
static_assert(execution_storage_constraints_match<kr::policy::InternedExecutionStorage<tyr::GroundTag>, tyr::LiftedTag, false>);
static_assert(execution_storage_constraints_match<kr::policy::InternedExecutionStorage<tyr::LiftedTag>, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<kr::policy::TransientExecutionStorage<tyr::GroundTag>, tyr::LiftedTag, false>);
static_assert(execution_storage_constraints_match<kr::policy::TransientExecutionStorage<tyr::LiftedTag>, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<int, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<UnrelatedExecutionStorage, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<MissingStoreStorage, tyr::GroundTag, false>);
static_assert(execution_storage_constraints_match<WrongRetainStorage, tyr::GroundTag, false>);

static_assert(!kr::policy::ExecutionStateViewConcept<kr::policy::ProgramStateView<tyr::GroundTag>, int>);
static_assert(!kr::policy::ExecutionStateViewConcept<kr::policy::ProgramStateView<tyr::GroundTag>, kr::policy::TransientExecutionStorage<tyr::GroundTag>>);
static_assert(
    !kr::policy::ExecutionStateViewConcept<kr::policy::ProgramStateBuilderView<tyr::GroundTag>, kr::policy::InternedExecutionStorage<tyr::GroundTag>>);

static_assert(kr::policy::ExecutionStateViewConcept<kr::policy::ProgramStateView<tyr::GroundTag>, kr::policy::InternedExecutionStorage<tyr::GroundTag>>);
static_assert(kr::policy::ExecutionStateViewConcept<kr::policy::ProgramStateView<tyr::LiftedTag>, kr::policy::InternedExecutionStorage<tyr::LiftedTag>>);
static_assert(
    kr::policy::ExecutionStateViewConcept<kr::policy::ProgramStateBuilderView<tyr::GroundTag>, kr::policy::TransientExecutionStorage<tyr::GroundTag>>);
static_assert(
    kr::policy::ExecutionStateViewConcept<kr::policy::ProgramStateBuilderView<tyr::LiftedTag>, kr::policy::TransientExecutionStorage<tyr::LiftedTag>>);
static_assert(!kr::policy::ExecutionStateViewConcept<int, kr::policy::InternedExecutionStorage<tyr::GroundTag>>);
static_assert(!kr::policy::ExecutionStateViewConcept<int, kr::policy::InternedExecutionStorage<tyr::LiftedTag>>);
static_assert(!kr::policy::ExecutionStateViewConcept<int, kr::policy::TransientExecutionStorage<tyr::GroundTag>>);
static_assert(!kr::policy::ExecutionStateViewConcept<int, kr::policy::TransientExecutionStorage<tyr::LiftedTag>>);

static_assert(kr::policy::EmitConcept<bool (*)(kr::policy::ProgramStep<tyr::GroundTag>), kr::policy::ProgramStep<tyr::GroundTag>>);
static_assert(!kr::policy::EmitConcept<void (*)(kr::policy::ProgramStep<tyr::GroundTag>), kr::policy::ProgramStep<tyr::GroundTag>>);
static_assert(kr::policy::StopConcept<bool (*)()>);
static_assert(!kr::policy::StopConcept<void (*)()>);

// Indexed sources can be inspected by transient execution, but emission needs its builder views.
static_assert(
    []<typename State>()
    {
        using Storage = kr::policy::TransientExecutionStorage<tyr::GroundTag>;
        using Context = kr::policy::RuleEvaluationContext<tyr::GroundTag,
                                                      Storage,
                                                      tyr::planning::SharedStateBuilderView<tyr::GroundTag>,
                                                      kr::dl::semantics::FullEvaluationPolicy<tyr::GroundTag>>;
        using Step = kr::policy::ProgramStep<tyr::GroundTag, kr::policy::StorageStoredState<Storage>>;
        return !requires(const kr::policy::detail::ActionRuleEvaluator<tyr::GroundTag>& evaluator,
                         Context& context,
                         State state,
                         bool (*emit)(Step),
                         bool (*stop)()) { evaluator.emit(context, state, emit, stop); };
    }.template operator()<kr::policy::ProgramStateView<tyr::GroundTag>>());

}  // namespace

TEST(RunirTests, PolicyUnknownActionRejectedDuringPreparationGround)
{
    expect_unknown_action_rejected_during_preparation<tyr::GroundTag, kr::policy::ActionTag>();
    expect_unknown_action_rejected_during_preparation<tyr::GroundTag, kr::policy::DoTag>();
}

}  // namespace runir::tests
