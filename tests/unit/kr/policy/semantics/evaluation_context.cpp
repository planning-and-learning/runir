// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <concepts>
#include <runir/kr/relational/syntax/repository.hpp>
#include <runir/kr/description_logic/semantics/denotation_repository.hpp>
#include <runir/kr/description_logic/semantics/evaluation_policy.hpp>
#include <runir/kr/description_logic/semantics/evaluation_storage.hpp>
#include <runir/kr/datalog/adaptors/semantics/evaluation.hpp>
#include <runir/kr/measures/adaptors/semantics/evaluation.hpp>
#include <runir/kr/relational/adaptors/semantics/evaluation.hpp>
#include <runir/kr/indexicals/adaptors/semantics/evaluation.hpp>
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
    using DescriptionLogicContext = kr::description_logic::semantics::StateEvaluationContext<Kind>;
    using RelationalContext = kr::relational::adaptors::Context<Kind>;
    using StateContext = kr::features::StateContext<Kind,
                                                    kr::indexicals::adaptors::Context,
                                                    DescriptionLogicContext,
                                                    RelationalContext,
                                                    kr::datalog::adaptors::Context,
                                                    kr::measures::adaptors::Context,
                                                    kr::arithmetic::adaptors::Context,
                                                    kr::propositional::adaptors::Context<Kind>>;
    using Context = kr::policy::TransitionEvaluationContext<Kind, StateContext, StateContext>;
    using ResultContext = decltype(std::declval<const DescriptionLogicContext&>().for_result(false));
    using ChildContext = decltype(std::declval<const DescriptionLogicContext&>().child_context());
    return kr::policy::TransitionEvaluationContextConcept<Context, Kind> && kr::features::StateEvaluationContextConcept<StateContext, Kind>
           && std::same_as<decltype(std::declval<Context&>().source_context()), StateContext&>
           && std::same_as<decltype(std::declval<Context&>().target_context()), StateContext&>
           && kr::description_logic::semantics::StateEvaluationContextConcept<DescriptionLogicContext&, Kind> && kr::description_logic::semantics::StateEvaluationContextConcept<ResultContext, Kind>
           && kr::description_logic::semantics::StateEvaluationContextConcept<ChildContext, Kind>
           && (std::same_as<ResultContext, DescriptionLogicContext> && std::same_as<ChildContext, DescriptionLogicContext>);
}

static_assert(mapped_context<tyr::GroundTag>());
static_assert(mapped_context<tyr::LiftedTag>());

static_assert(kr::description_logic::semantics::EvaluationPolicyConcept<kr::description_logic::semantics::FullEvaluationPolicy<tyr::GroundTag>, tyr::GroundTag>);
static_assert(kr::description_logic::semantics::EvaluationPolicyConcept<kr::description_logic::semantics::FullEvaluationPolicy<tyr::LiftedTag>, tyr::LiftedTag>);
static_assert(kr::description_logic::semantics::EvaluationPolicyConcept<kr::description_logic::semantics::DeltaEvaluationPolicy<tyr::GroundTag>, tyr::GroundTag>);
static_assert(kr::description_logic::semantics::EvaluationPolicyConcept<kr::description_logic::semantics::DeltaEvaluationPolicy<tyr::LiftedTag>, tyr::LiftedTag>);
static_assert(!kr::description_logic::semantics::EvaluationPolicyConcept<kr::description_logic::semantics::FullEvaluationPolicy<tyr::GroundTag>, tyr::LiftedTag>);

struct InvalidTargetPolicy : kr::description_logic::semantics::FullEvaluationPolicy<tyr::GroundTag>
{
    using FullEvaluationPolicy::FullEvaluationPolicy;
    int make_target_context(kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>);
};

static_assert(!kr::description_logic::semantics::EvaluationPolicyConcept<InvalidTargetPolicy, tyr::GroundTag>);

template<typename ConceptResult, typename RoleResult>
struct ResultContext
{
};

template<tyr::TaskKind Kind, typename ConceptResult, typename RoleResult>
ConceptResult evaluate(kr::description_logic::ConstructorView<kr::description_logic::ConceptTag>, ResultContext<ConceptResult, RoleResult>&);
template<tyr::TaskKind Kind, typename ConceptResult, typename RoleResult>
RoleResult evaluate(kr::description_logic::ConstructorView<kr::description_logic::RoleTag>, ResultContext<ConceptResult, RoleResult>&);
template<tyr::TaskKind Kind, kr::description_logic::BooleanOrNumericalTag Category, typename ConceptResult, typename RoleResult>
kr::description_logic::semantics::DenotationView<Category> evaluate(kr::description_logic::ConstructorView<Category>, ResultContext<ConceptResult, RoleResult>&);

using ConceptResult = kr::description_logic::semantics::DenotationView<kr::description_logic::ConceptTag>;
using RoleResult = kr::description_logic::semantics::DenotationView<kr::description_logic::RoleTag>;
static_assert(kr::description_logic::semantics::EvaluationContextConcept<ResultContext<ConceptResult, RoleResult>, tyr::GroundTag>);
static_assert(!kr::description_logic::semantics::EvaluationContextConcept<ResultContext<int, RoleResult>, tyr::GroundTag>);
static_assert(!kr::description_logic::semantics::EvaluationContextConcept<ResultContext<RoleResult, ConceptResult>, tyr::GroundTag>);

template<kr::description_logic::ValueCategoryTag Category>
constexpr bool denotation_views()
{
    return kr::description_logic::semantics::DenotationViewConcept<kr::description_logic::semantics::DenotationView<Category>, Category>
           && kr::description_logic::semantics::DenotationViewConcept<const kr::description_logic::semantics::DenotationBuilderView<Category>&, Category>
           && !kr::description_logic::semantics::DenotationViewConcept<int, Category>;
}

static_assert(denotation_views<kr::description_logic::BooleanTag>());
static_assert(denotation_views<kr::description_logic::NumericalTag>());
static_assert(denotation_views<kr::description_logic::ConceptTag>());
static_assert(denotation_views<kr::description_logic::RoleTag>());

template<tyr::TaskKind Kind>
constexpr bool evaluation_policies_accept_borrowed_states()
{
    using Inputs = kr::description_logic::semantics::StateEvaluationContext<Kind>;
    return kr::description_logic::semantics::EvaluationPolicyConcept<kr::description_logic::semantics::FullEvaluationPolicy<Kind>, Kind>
           && kr::description_logic::semantics::EvaluationPolicyConcept<kr::description_logic::semantics::DeltaEvaluationPolicy<Kind>, Kind>
           && kr::description_logic::semantics::EvaluationContextConcept<Inputs, Kind>
           && kr::description_logic::semantics::EvaluationContextConcept<kr::description_logic::semantics::incremental::StateEvaluation<Kind, Inputs>, Kind>;
}

static_assert(evaluation_policies_accept_borrowed_states<tyr::GroundTag>());
static_assert(evaluation_policies_accept_borrowed_states<tyr::LiftedTag>());

struct NameOnlyContext
{
    void source_state() const;
    void target_state() const;
};

using ExtStateContext =
    kr::features::StateContext<tyr::GroundTag,
                               kr::indexicals::adaptors::Context,
                               kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>,
                               kr::relational::adaptors::Context<tyr::GroundTag>,
                               kr::datalog::adaptors::Context,
                               kr::measures::adaptors::Context,
                               kr::arithmetic::adaptors::Context,
                               kr::propositional::adaptors::Context<tyr::GroundTag>>;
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

static_assert(kr::features::StateEvaluationContextConcept<ExtStateContext, tyr::GroundTag>);
static_assert(!kr::features::StateEvaluationContextConcept<ExtStateContext, tyr::LiftedTag>);
static_assert(!kr::features::StateEvaluationContextConcept<const ExtStateContext&, tyr::GroundTag>);
static_assert(!kr::features::StateEvaluationContextConcept<ExtStateContext, int>);
static_assert(!kr::features::StateEvaluationContextConcept<NameOnlyContext, tyr::GroundTag>);

static_assert(kr::policy::TransitionEvaluationContextConcept<ExtContext, tyr::GroundTag>);
static_assert(!kr::policy::TransitionEvaluationContextConcept<ExtContext, tyr::LiftedTag>);

using Condition = urd::index<kr::policy::ConcreteCondition<kr::description_logic::BooleanTag, kr::policy::Positive>>;
using ExtCondition = urd::index_view<typename Condition::element_type, kr::policy::Repository>;
using ExtEffect = urd::index_view<kr::policy::ConcreteEffect<kr::description_logic::BooleanTag, kr::policy::Positive>, kr::policy::Repository>;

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
