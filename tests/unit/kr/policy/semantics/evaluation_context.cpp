// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <concepts>
#include <runir/kr/relational/syntax/query_repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/evaluation_policy.hpp>
#include <runir/kr/dl/semantics/evaluation_storage.hpp>
#include <runir/kr/features/semantics/state_evaluation_context.hpp>
#include <runir/kr/policy/semantics/compatibility.hpp>
#include <runir/kr/policy/syntax/repository.hpp>
#include <runir/kr/policy/declarations.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <utility>

namespace runir::tests::policy_evaluation_context
{
namespace
{

template<tyr::TaskKind Kind>
constexpr bool mapped_context()
{
    using StateContext = kr::dl::semantics::StateEvaluationContext<Kind>;
    using Context = kr::policy::TransitionEvaluationContext<Kind, StateContext, StateContext>;
    using ResultContext = decltype(std::declval<const StateContext&>().for_result(false));
    using ChildContext = decltype(std::declval<const StateContext&>().child_context());
    return kr::policy::TransitionEvaluationContextConcept<Context, Kind> && kr::features::StateEvaluationContextConcept<StateContext, Kind>
           && std::same_as<decltype(std::declval<Context&>().source_context()), StateContext&>
           && std::same_as<decltype(std::declval<Context&>().target_context()), StateContext&>
           && kr::dl::semantics::StateEvaluationContextConcept<StateContext&, Kind> && kr::dl::semantics::StateEvaluationContextConcept<ResultContext, Kind>
           && kr::dl::semantics::StateEvaluationContextConcept<ChildContext, Kind>
           && (std::same_as<ResultContext, StateContext> && std::same_as<ChildContext, StateContext>);
}

static_assert(mapped_context<tyr::GroundTag>());
static_assert(mapped_context<tyr::LiftedTag>());

static_assert(kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::FullEvaluationPolicy<tyr::GroundTag>, tyr::GroundTag>);
static_assert(kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::FullEvaluationPolicy<tyr::LiftedTag>, tyr::LiftedTag>);
static_assert(kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::DeltaEvaluationPolicy<tyr::GroundTag>, tyr::GroundTag>);
static_assert(kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::DeltaEvaluationPolicy<tyr::LiftedTag>, tyr::LiftedTag>);
static_assert(!kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::FullEvaluationPolicy<tyr::GroundTag>, tyr::LiftedTag>);

struct InvalidTargetPolicy : kr::dl::semantics::FullEvaluationPolicy<tyr::GroundTag>
{
    using FullEvaluationPolicy::FullEvaluationPolicy;
    int make_target_context(kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>);
};

static_assert(!kr::dl::semantics::EvaluationPolicyConcept<InvalidTargetPolicy, tyr::GroundTag>);

template<typename ConceptResult, typename RoleResult>
struct ResultContext
{
};

template<tyr::TaskKind Kind, typename ConceptResult, typename RoleResult>
ConceptResult evaluate(kr::dl::ConstructorView<kr::dl::ConceptTag>, ResultContext<ConceptResult, RoleResult>&);
template<tyr::TaskKind Kind, typename ConceptResult, typename RoleResult>
RoleResult evaluate(kr::dl::ConstructorView<kr::dl::RoleTag>, ResultContext<ConceptResult, RoleResult>&);
template<tyr::TaskKind Kind, kr::dl::BooleanOrNumericalTag Category, typename ConceptResult, typename RoleResult>
kr::dl::semantics::DenotationView<Category> evaluate(kr::dl::ConstructorView<Category>, ResultContext<ConceptResult, RoleResult>&);
template<tyr::TaskKind Kind, typename ConceptResult, typename RoleResult>
kr::dl::semantics::QueryDenotationView evaluate(kr::dl::QueryView<>, ResultContext<ConceptResult, RoleResult>&);

using ConceptResult = kr::dl::semantics::DenotationView<kr::dl::ConceptTag>;
using RoleResult = kr::dl::semantics::DenotationView<kr::dl::RoleTag>;
static_assert(kr::dl::semantics::EvaluationContextConcept<ResultContext<ConceptResult, RoleResult>, tyr::GroundTag>);
static_assert(!kr::dl::semantics::EvaluationContextConcept<ResultContext<int, RoleResult>, tyr::GroundTag>);
static_assert(!kr::dl::semantics::EvaluationContextConcept<ResultContext<RoleResult, ConceptResult>, tyr::GroundTag>);

template<kr::dl::CategoryTag Category>
constexpr bool denotation_views()
{
    return kr::dl::semantics::DenotationViewConcept<kr::dl::semantics::DenotationView<Category>, Category>
           && kr::dl::semantics::DenotationViewConcept<const kr::dl::semantics::DenotationBuilderView<Category>&, Category>
           && !kr::dl::semantics::DenotationViewConcept<int, Category>;
}

static_assert(denotation_views<kr::dl::BooleanTag>());
static_assert(denotation_views<kr::dl::NumericalTag>());
static_assert(denotation_views<kr::dl::ConceptTag>());
static_assert(denotation_views<kr::dl::RoleTag>());

template<tyr::TaskKind Kind>
constexpr bool evaluation_policies_accept_borrowed_states()
{
    using Inputs = kr::dl::semantics::StateEvaluationContext<Kind, tyr::planning::StateBuilderView<Kind>>;
    return kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::FullEvaluationPolicy<Kind>, Kind>
           && kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::DeltaEvaluationPolicy<Kind>, Kind>
           && kr::dl::semantics::EvaluationContextConcept<Inputs, Kind>
           && kr::dl::semantics::EvaluationContextConcept<kr::dl::semantics::incremental::StateEvaluation<Kind, Inputs>, Kind>;
}

static_assert(evaluation_policies_accept_borrowed_states<tyr::GroundTag>());
static_assert(evaluation_policies_accept_borrowed_states<tyr::LiftedTag>());

struct NameOnlyContext
{
    void source_state() const;
    void target_state() const;
};

using ExtStateContext = kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>;
using ExtContext = kr::policy::TransitionEvaluationContext<tyr::GroundTag, ExtStateContext, ExtStateContext>;

// The returned resources identify the task kind.
struct ResourceContext
{

    ExtContext* transition;

    auto& source_context() { return transition->source_context(); }

    auto& target_context() { return transition->target_context(); }
};

using PolicyResourceContext = ResourceContext;

static_assert(kr::policy::TransitionEvaluationContextConcept<PolicyResourceContext, tyr::GroundTag>);
static_assert(!kr::policy::TransitionEvaluationContextConcept<PolicyResourceContext, tyr::LiftedTag>);

static_assert(kr::dl::semantics::StateEvaluationContextConcept<ExtStateContext, tyr::GroundTag>);
static_assert(!kr::dl::semantics::StateEvaluationContextConcept<ExtStateContext, tyr::LiftedTag>);
static_assert(!kr::dl::semantics::StateEvaluationContextConcept<const ExtStateContext&, tyr::GroundTag>);
static_assert(!kr::dl::semantics::StateEvaluationContextConcept<ExtStateContext, int>);
static_assert(!kr::dl::semantics::StateEvaluationContextConcept<NameOnlyContext, tyr::GroundTag>);

static_assert(kr::policy::TransitionEvaluationContextConcept<ExtContext, tyr::GroundTag>);
static_assert(!kr::policy::TransitionEvaluationContextConcept<ExtContext, tyr::LiftedTag>);

using Condition = urd::index<kr::policy::ConcreteCondition<kr::dl::BooleanTag, kr::policy::Positive>>;
using ExtCondition = urd::index_view<typename Condition::element_type, kr::policy::Repository>;
using ExtEffect = urd::index_view<kr::policy::ConcreteEffect<kr::dl::BooleanTag, kr::policy::Positive>, kr::policy::Repository>;

using kr::policy::is_compatible_with;

template<typename Kind, typename Value, typename Context>
concept CanCheckCompatibility = requires(Value value, Context& context) {
    { is_compatible_with<Kind>(value, context) } -> std::same_as<bool>;
};

// A condition reads a state; on a transition it is checked against the transition's source context.
static_assert(CanCheckCompatibility<tyr::GroundTag, ExtCondition, ExtStateContext> && !CanCheckCompatibility<tyr::GroundTag, ExtCondition, ExtContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, ExtCondition, NameOnlyContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, ExtCondition, ExtStateContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, ExtCondition, ExtContext>);

static_assert(!CanCheckCompatibility<tyr::GroundTag, ExtCondition, PolicyResourceContext>);
static_assert(CanCheckCompatibility<tyr::GroundTag, ExtEffect, PolicyResourceContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, ExtEffect, PolicyResourceContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, ExtEffect, ExtStateContext>);


// Instantiate the compatibility bodies through a structural transition context.
[[maybe_unused]] bool check_structural_compatibility(ExtCondition condition, ExtEffect effect, PolicyResourceContext& context)
{
    return kr::policy::is_compatible_with<tyr::GroundTag>(condition, context.source_context())
           && kr::policy::is_compatible_with<tyr::GroundTag>(effect, context);
}

}  // namespace
}  // namespace runir::tests::policy_evaluation_context
