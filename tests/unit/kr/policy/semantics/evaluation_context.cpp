// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <concepts>
#include <runir/kr/features/semantics/context.hpp>
#include <runir/kr/policy/declarations.hpp>
#include <runir/kr/policy/semantics/compatibility.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <utility>

namespace runir::tests::policy_evaluation_context
{
namespace
{

template<tyr::TaskKind Kind>
constexpr bool transition_context()
{
    using Context = kr::policy::TransitionEvaluationContext<Kind>;
    return kr::policy::TransitionEvaluationContextConcept<Context, Kind>
           && std::same_as<decltype(std::declval<Context&>().source_context()), kr::features::Context<Kind>&>
           && std::same_as<decltype(std::declval<Context&>().target_context()), kr::features::Context<Kind>&>;
}

static_assert(transition_context<tyr::GroundTag>());
static_assert(transition_context<tyr::LiftedTag>());

struct NameOnlyContext
{
    void source_state() const;
    void target_state() const;
};

using GroundContext = kr::features::Context<tyr::GroundTag>;
using GroundTransition = kr::policy::TransitionEvaluationContext<tyr::GroundTag>;

// The returned contexts identify the task kind.
struct ResourceContext
{
    GroundTransition* transition;

    [[nodiscard]] auto& source_context() const { return transition->source_context(); }

    [[nodiscard]] auto& target_context() const { return transition->target_context(); }
};

static_assert(kr::policy::TransitionEvaluationContextConcept<ResourceContext, tyr::GroundTag>);
static_assert(!kr::policy::TransitionEvaluationContextConcept<ResourceContext, tyr::LiftedTag>);
static_assert(!kr::policy::TransitionEvaluationContextConcept<NameOnlyContext, tyr::GroundTag>);
static_assert(!kr::policy::TransitionEvaluationContextConcept<GroundTransition, tyr::LiftedTag>);

using ExtCondition = urd::index_view<kr::policy::ConcreteCondition<runir::kr::features::BooleanTag, kr::policy::Positive>, kr::policy::Repository>;
using ExtEffect = urd::index_view<kr::policy::ConcreteEffect<runir::kr::features::BooleanTag, kr::policy::Positive>, kr::policy::Repository>;

using kr::policy::is_compatible_with;

template<typename Kind, typename Value, typename Context>
concept CanCheckCompatibility = requires(Value value, Context& context) {
    { is_compatible_with<Kind>(value, context) } -> std::same_as<bool>;
};

// A condition reads a state; on a transition it is checked against the transition's source context.
static_assert(CanCheckCompatibility<tyr::GroundTag, ExtCondition, GroundContext> && !CanCheckCompatibility<tyr::GroundTag, ExtCondition, GroundTransition>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, ExtCondition, NameOnlyContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, ExtCondition, GroundContext>);
static_assert(CanCheckCompatibility<tyr::GroundTag, ExtEffect, ResourceContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, ExtEffect, ResourceContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, ExtEffect, GroundContext>);

}  // namespace
}  // namespace runir::tests::policy_evaluation_context
