// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include <concepts>
#include <runir/kr/database/syntax/query_repository.hpp>
#include <runir/kr/dl/semantics/denotation_repository.hpp>
#include <runir/kr/dl/semantics/evaluation_policy.hpp>
#include <runir/kr/dl/semantics/evaluation_storage.hpp>
#include <runir/kr/ps/base/compatibility.hpp>
#include <runir/kr/ps/base/repository.hpp>
#include <runir/kr/ps/compatibility.hpp>
#include <runir/kr/ps/ext/repository.hpp>
#include <runir/kr/ps/family_traits.hpp>
#include <runir/kr/ps/icp/repository.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <utility>

namespace runir::tests::ps_evaluation_context
{
namespace
{

template<kr::FamilyTag Family, tyr::TaskKind Kind>
constexpr bool mapped_context()
{
    using Context = kr::ps::dl::TransitionEvaluationContext<Family, Kind>;
    using StateContext = kr::dl::semantics::StateEvaluationContext<Kind>;
    using ResultContext = decltype(std::declval<const StateContext&>().for_result(false));
    using ChildContext = decltype(std::declval<const StateContext&>().child_context());
    return kr::ps::dl::TransitionEvaluationContextConcept<Context, Family, Kind>
           && std::same_as<decltype(std::declval<Context&>().get_source_context()), StateContext&>
           && std::same_as<decltype(std::declval<Context&>().get_target_context()), StateContext&>
           && kr::dl::semantics::StateEvaluationContextConcept<StateContext&, Kind> && kr::dl::semantics::StateEvaluationContextConcept<ResultContext, Kind>
           && kr::dl::semantics::StateEvaluationContextConcept<ChildContext, Kind>
           && (std::same_as<ResultContext, StateContext> && std::same_as<ChildContext, StateContext>);
}

static_assert(mapped_context<kr::BaseFamilyTag, tyr::GroundTag>());
static_assert(mapped_context<kr::BaseFamilyTag, tyr::LiftedTag>());
static_assert(mapped_context<kr::ExtFamilyTag, tyr::GroundTag>());
static_assert(mapped_context<kr::ExtFamilyTag, tyr::LiftedTag>());
static_assert(mapped_context<kr::IcpFamilyTag, tyr::GroundTag>());
static_assert(mapped_context<kr::IcpFamilyTag, tyr::LiftedTag>());
static_assert(mapped_context<kr::UnsFamilyTag, tyr::GroundTag>());
static_assert(mapped_context<kr::UnsFamilyTag, tyr::LiftedTag>());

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

template<kr::FamilyTag Family, tyr::TaskKind Kind>
constexpr bool evaluation_policies_accept_borrowed_states()
{
    using Inputs = kr::dl::semantics::StateEvaluationContext<Kind, tyr::planning::StateBuilderView<Kind>>;
    return kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::FullEvaluationPolicy<Kind>, Kind>
           && kr::dl::semantics::EvaluationPolicyConcept<kr::dl::semantics::DeltaEvaluationPolicy<Kind>, Kind>
           && kr::dl::semantics::EvaluationContextConcept<Inputs, Kind>
           && kr::dl::semantics::EvaluationContextConcept<kr::dl::semantics::incremental::StateEvaluation<Kind, Inputs>, Kind>;
}

static_assert(evaluation_policies_accept_borrowed_states<kr::BaseFamilyTag, tyr::GroundTag>());
static_assert(evaluation_policies_accept_borrowed_states<kr::BaseFamilyTag, tyr::LiftedTag>());
static_assert(evaluation_policies_accept_borrowed_states<kr::ExtFamilyTag, tyr::GroundTag>());
static_assert(evaluation_policies_accept_borrowed_states<kr::ExtFamilyTag, tyr::LiftedTag>());
static_assert(evaluation_policies_accept_borrowed_states<kr::UnsFamilyTag, tyr::GroundTag>());
static_assert(evaluation_policies_accept_borrowed_states<kr::UnsFamilyTag, tyr::LiftedTag>());

struct NameOnlyContext
{
    void get_source_state() const;
    void get_target_state() const;
};

using BaseContext = kr::ps::dl::TransitionEvaluationContext<kr::BaseFamilyTag, tyr::GroundTag>;
using ExtContext = kr::ps::dl::TransitionEvaluationContext<kr::ExtFamilyTag, tyr::GroundTag>;
using IcpContext = kr::ps::dl::TransitionEvaluationContext<kr::IcpFamilyTag, tyr::GroundTag>;
using ExtStateContext = kr::dl::semantics::StateEvaluationContext<tyr::GroundTag>;

// The returned resources identify the task kind; the PS family still distinguishes ICP from Ext.
template<kr::FamilyTag Family>
struct ResourceContext
{
    using FamilyType = Family;

    kr::ps::dl::TransitionEvaluationContext<Family, tyr::GroundTag>* transition;

    auto& get_source_context() { return transition->get_source_context(); }

    auto& get_target_context() { return transition->get_target_context(); }
};

using IcpResourceContext = ResourceContext<kr::IcpFamilyTag>;
using BaseResourceContext = ResourceContext<kr::BaseFamilyTag>;

static_assert(kr::ps::dl::TransitionEvaluationContextConcept<IcpResourceContext, kr::IcpFamilyTag, tyr::GroundTag>);
static_assert(!kr::ps::dl::TransitionEvaluationContextConcept<IcpResourceContext, kr::IcpFamilyTag, tyr::LiftedTag>);
static_assert(!kr::ps::dl::TransitionEvaluationContextConcept<IcpResourceContext, kr::ExtFamilyTag, tyr::GroundTag>);

static_assert(kr::dl::semantics::StateEvaluationContextConcept<ExtStateContext, tyr::GroundTag>);
static_assert(!kr::dl::semantics::StateEvaluationContextConcept<ExtStateContext, tyr::LiftedTag>);
static_assert(!kr::dl::semantics::StateEvaluationContextConcept<const ExtStateContext&, tyr::GroundTag>);
static_assert(!kr::dl::semantics::StateEvaluationContextConcept<ExtStateContext, int>);
static_assert(!kr::dl::semantics::StateEvaluationContextConcept<NameOnlyContext, tyr::GroundTag>);

static_assert(kr::ps::dl::TransitionEvaluationContextConcept<IcpContext, kr::IcpFamilyTag, tyr::GroundTag>);
static_assert(!kr::ps::dl::TransitionEvaluationContextConcept<IcpContext, kr::IcpFamilyTag, tyr::LiftedTag>);

template<typename Family>
using Condition = urd::index<kr::ps::ConcreteCondition<Family, kr::dl::BooleanTag, kr::ps::dl::Positive>>;
using BaseCondition = urd::index_view<typename Condition<kr::BaseFamilyTag>::element_type, kr::ps::base::Repository>;
using ExtCondition = urd::index_view<typename Condition<kr::ExtFamilyTag>::element_type, kr::ps::ext::Repository>;
using IcpCondition = urd::index_view<typename Condition<kr::IcpFamilyTag>::element_type, kr::ps::icp::Repository>;
using IcpEffect = urd::index_view<kr::ps::ConcreteEffect<kr::IcpFamilyTag, kr::dl::BooleanTag, kr::ps::dl::Positive>, kr::ps::icp::Repository>;

using kr::ps::is_compatible_with;
using kr::ps::base::is_compatible_with;

template<typename Kind, typename Value, typename Context>
concept CanCheckCompatibility = requires(Value value, Context& context) {
    { is_compatible_with<Kind>(value, context) } -> std::same_as<bool>;
};

static_assert(CanCheckCompatibility<tyr::GroundTag, BaseCondition, BaseContext> && CanCheckCompatibility<tyr::GroundTag, BaseCondition, ExtStateContext>);
static_assert(CanCheckCompatibility<tyr::GroundTag, ExtCondition, ExtContext> && CanCheckCompatibility<tyr::GroundTag, ExtCondition, ExtStateContext>);
static_assert(CanCheckCompatibility<tyr::GroundTag, IcpCondition, IcpContext> && CanCheckCompatibility<tyr::GroundTag, IcpCondition, ExtStateContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, IcpCondition, ExtContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, ExtCondition, IcpContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, BaseCondition, NameOnlyContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, BaseCondition, ExtStateContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, BaseCondition, BaseContext>);

static_assert(CanCheckCompatibility<tyr::GroundTag, IcpCondition, IcpResourceContext>);
static_assert(CanCheckCompatibility<tyr::GroundTag, IcpEffect, IcpResourceContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, IcpCondition, IcpResourceContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, IcpEffect, IcpResourceContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, ExtCondition, IcpResourceContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, IcpEffect, ExtContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, IcpEffect, ExtStateContext>);

static_assert(CanCheckCompatibility<tyr::GroundTag, kr::ps::base::RuleView, BaseResourceContext>);
static_assert(CanCheckCompatibility<tyr::GroundTag, kr::ps::base::SketchView, BaseResourceContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, kr::ps::base::RuleView, BaseResourceContext>);
static_assert(!CanCheckCompatibility<tyr::LiftedTag, kr::ps::base::SketchView, BaseResourceContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, kr::ps::base::RuleView, IcpResourceContext>);
static_assert(!CanCheckCompatibility<tyr::GroundTag, kr::ps::base::SketchView, IcpResourceContext>);

// Instantiate the compatibility bodies through a structural transition context.
[[maybe_unused]] bool check_structural_compatibility(IcpCondition condition,
                                                     IcpEffect effect,
                                                     IcpResourceContext& context,
                                                     kr::ps::base::RuleView rule,
                                                     kr::ps::base::SketchView sketch,
                                                     BaseResourceContext& base_context)
{
    return kr::ps::is_compatible_with<tyr::GroundTag>(condition, context) && kr::ps::is_compatible_with<tyr::GroundTag>(effect, context)
           && kr::ps::base::is_compatible_with<tyr::GroundTag>(rule, base_context) && kr::ps::base::is_compatible_with<tyr::GroundTag>(sketch, base_context);
}

}  // namespace
}  // namespace runir::tests::ps_evaluation_context
