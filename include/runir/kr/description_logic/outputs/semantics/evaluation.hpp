// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/inputs/semantics/bind.hpp"
#include "runir/kr/description_logic/inputs/syntax/inputs.hpp"
#include "runir/kr/description_logic/outputs/declarations.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_detail.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace runir::kr::policy
{
class Repository;
}

namespace runir::kr::description_logic::outputs
{

/// A DL unit's key: a constructor (equal subexpressions share a unit).
template<runir::kr::description_logic::CategoryTag Category>
using Key = runir::kr::description_logic::ConstructorView<Category>;

/// A constructor's unit (docs/evaluation/description-logic.rst): its evaluator, prepared once with its operands' keys,
/// which keeps its denotation and change.
template<runir::kr::description_logic::CategoryTag Category>
struct Unit
{
private:
    using ConceptEvaluator =
        std::variant<runir::kr::description_logic::semantics::incremental::detail::StaticEvaluator<Category>,
                   runir::kr::description_logic::semantics::incremental::detail::AtomicEvaluator<Category, tyr::formalism::FluentTag>,
                   runir::kr::description_logic::semantics::incremental::detail::AtomicEvaluator<Category, tyr::formalism::DerivedTag>,
                   runir::kr::description_logic::semantics::incremental::detail::UnarySetEvaluator<Category, NegationTag, ConceptTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, IntersectionTag, ConceptTag, ConceptTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, UnionTag, ConceptTag, ConceptTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, ValueRestrictionTag, RoleTag, ConceptTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, ExistentialQuantificationTag, RoleTag, ConceptTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, RoleValueMapTag, RoleTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, AgreementTag, RoleTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::NumberRestrictionEvaluator<AtLeastNumberRestrictionTag>,
                   runir::kr::description_logic::semantics::incremental::detail::NumberRestrictionEvaluator<AtMostNumberRestrictionTag>,
                   runir::kr::description_logic::semantics::incremental::detail::NumberRestrictionEvaluator<ExactNumberRestrictionTag>,
                   runir::kr::description_logic::semantics::incremental::detail::QualifiedNumberRestrictionEvaluator<QualifiedAtLeastNumberRestrictionTag>,
                   runir::kr::description_logic::semantics::incremental::detail::QualifiedNumberRestrictionEvaluator<QualifiedAtMostNumberRestrictionTag>,
                   runir::kr::description_logic::semantics::incremental::detail::QualifiedNumberRestrictionEvaluator<QualifiedExactNumberRestrictionTag>,
                   runir::kr::description_logic::semantics::incremental::detail::FillersEvaluator,
                   runir::kr::description_logic::semantics::incremental::detail::InputEvaluator<Category>>;
    using RoleEvaluator =
        std::variant<runir::kr::description_logic::semantics::incremental::detail::StaticEvaluator<Category>,
                   runir::kr::description_logic::semantics::incremental::detail::AtomicEvaluator<Category, tyr::formalism::FluentTag>,
                   runir::kr::description_logic::semantics::incremental::detail::AtomicEvaluator<Category, tyr::formalism::DerivedTag>,
                   runir::kr::description_logic::semantics::incremental::detail::UnarySetEvaluator<Category, ComplementTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::UnarySetEvaluator<Category, InverseTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::UnarySetEvaluator<Category, IdentityTag, ConceptTag>,
                   runir::kr::description_logic::semantics::incremental::detail::UnarySetEvaluator<Category, TransitiveClosureTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::UnarySetEvaluator<Category, ReflexiveTransitiveClosureTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, IntersectionTag, RoleTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, UnionTag, RoleTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, RestrictionTag, RoleTag, ConceptTag>,
                   runir::kr::description_logic::semantics::incremental::detail::BinarySetEvaluator<Category, CompositionTag, RoleTag, RoleTag>,
                   runir::kr::description_logic::semantics::incremental::detail::InputEvaluator<Category>>;

public:
    using Evaluator = std::conditional_t<std::same_as<Category, ConceptTag>, ConceptEvaluator, RoleEvaluator>;

    Key<Category> key;
    /// Its operands' keys: an update needs each operand's change.
    urd::Store<urd::sequence<std::variant<Key<ConceptTag>, Key<RoleTag>>>> operands;
    Evaluator evaluator;

    explicit Unit(Key<Category> key_) :
        key(key_),
        evaluator(std::visit([&](auto concrete) { return prepare(concrete); }, key_.variant()))
    {
    }

    [[nodiscard]] ygg::FreeRelationBuilderView result() const
    { return std::visit([](const auto& state) { return state.value.result(); }, evaluator); }

    [[nodiscard]] const runir::kr::features::incremental::Delta<runir::kr::features::RelationTag>& delta() const
    {
        return std::visit([](const auto& state) -> const runir::kr::features::incremental::Delta<runir::kr::features::RelationTag>& { return state.value.delta(); },
                          evaluator);
    }

private:
    template<runir::kr::description_logic::CategoryTag Operand>
    Key<Operand> operand(Key<Operand> operand_key)
    {
        operands.push_back(operand_key);
        return operand_key;
    }

    template<template<typename, typename> typename Expression, typename Tag, typename C>
    Evaluator prepare(urd::index_view<Expression<SemanticFamily, Tag>, C> expression)
    {
        namespace detail = runir::kr::description_logic::semantics::incremental::detail;
        // An input reads its bound feature's value, static or not; another static constructor is denoted once.
        if constexpr (std::same_as<Tag, InputTag>)
            return detail::InputEvaluator<Category>(expression.input().identifier());
        else if (key.is_static())
            return detail::StaticEvaluator<Category>(key);
        else if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::FluentTag>>)
            return detail::AtomicEvaluator<Category, tyr::formalism::FluentTag>(expression.predicate());
        else if constexpr (std::same_as<Tag, AtomicStateTag<tyr::formalism::DerivedTag>>)
            return detail::AtomicEvaluator<Category, tyr::formalism::DerivedTag>(expression.predicate());
        else if constexpr (std::same_as<Tag, QualifiedAtLeastNumberRestrictionTag> || std::same_as<Tag, QualifiedAtMostNumberRestrictionTag>
                           || std::same_as<Tag, QualifiedExactNumberRestrictionTag>)
            return detail::QualifiedNumberRestrictionEvaluator<Tag>(operand(expression.role()), operand(expression.qualifier()), expression.n());
        else if constexpr (std::same_as<Tag, AtLeastNumberRestrictionTag> || std::same_as<Tag, AtMostNumberRestrictionTag>
                           || std::same_as<Tag, ExactNumberRestrictionTag>)
            return detail::NumberRestrictionEvaluator<Tag>(operand(expression.role()), expression.n());
        else if constexpr (std::same_as<Tag, RoleFillersTag>)
            return detail::FillersEvaluator(operand(expression.role()), expression);
        else if constexpr (std::same_as<Tag, IntersectionTag> || std::same_as<Tag, UnionTag>)
            return detail::BinarySetEvaluator<Category, Tag, Category, Category>(operand(expression.left_operand()), operand(expression.right_operand()));
        else if constexpr (std::same_as<Tag, NegationTag> || std::same_as<Tag, ComplementTag> || std::same_as<Tag, InverseTag>
                           || std::same_as<Tag, TransitiveClosureTag> || std::same_as<Tag, ReflexiveTransitiveClosureTag>)
            return detail::UnarySetEvaluator<Category, Tag, Category>(operand(expression.operand()));
        else if constexpr (std::same_as<Tag, IdentityTag>)
            return detail::UnarySetEvaluator<Category, Tag, ConceptTag>(operand(expression.operand()));
        else if constexpr (std::same_as<Tag, RestrictionTag> || std::same_as<Tag, ValueRestrictionTag> || std::same_as<Tag, ExistentialQuantificationTag>)
            return detail::BinarySetEvaluator<Category, Tag, RoleTag, ConceptTag>(operand(expression.role()), operand(expression.qualifier()));
        else if constexpr (std::same_as<Tag, CompositionTag> || std::same_as<Tag, RoleValueMapTag> || std::same_as<Tag, AgreementTag>)
            return detail::BinarySetEvaluator<Category, Tag, RoleTag, RoleTag>(operand(expression.left_operand()), operand(expression.right_operand()));
        else
            throw std::logic_error("DL evaluation: a constructor without a dynamic evaluator is static.");
    }
};

using Units = runir::kr::features::Units<runir::kr::description_logic::CategoryTags, Key, Unit>;

template<tyr::TaskKind Kind>
using Context = runir::kr::features::UnitContext<Units, Kind>;

/// A DL feature's unit is its constructor's, a concept's or a role's.
template<typename C>
std::variant<Key<ConceptTag>, Key<RoleTag>> key(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C> feature)
{ return std::visit([](auto expression) -> std::variant<Key<ConceptTag>, Key<RoleTag>> { return expression; }, feature.expression()); }

/// A constructor over static predicates, the goal or the objects only.
template<runir::kr::description_logic::CategoryTag Category>
bool is_static(const Unit<Category>& unit)
{ return unit.key.is_static(); }

template<tyr::TaskKind Kind, runir::kr::description_logic::CategoryTag Category>
void initialize(Unit<Category>& unit, Context<Kind>& language_context)
{
    std::visit(
        [&](auto& evaluator)
        {
            evaluator.initialize(language_context);
            evaluator.value.clear_delta();
        },
        unit.evaluator);
}

/// By the constructor's update rule, from its operands' changes and the state's atom changes; false where an operand's
/// change is unknown.
template<tyr::TaskKind Kind, runir::kr::description_logic::CategoryTag Category>
bool update(Unit<Category>& unit, Context<Kind>& language_context)
{
    for (const auto& operand : unit.operands)
        if (!std::visit(
                [&]<typename Operand>(Key<Operand> operand_key)
                {
                    const auto& entry = runir::kr::features::read<Operand>(language_context, operand_key);
                    return entry.from != 0 && entry.from == language_context.second.previous();
                },
                operand))
            return false;
    return std::visit(
        [&](auto& evaluator)
        {
            evaluator.value.clear_delta();
            return evaluator.update(language_context);
        },
        unit.evaluator);
}

/// A DL feature's value and change: its constructor's denotation and its change.
template<runir::kr::description_logic::CategoryTag Category, typename C>
runir::kr::features::Value<runir::kr::features::RelationTag> value(const Unit<Category>& unit,
                                                                   urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C> /*feature*/)
{ return unit.result(); }

template<runir::kr::description_logic::CategoryTag Category, typename C>
runir::kr::features::Change<runir::kr::features::RelationTag> delta(const Unit<Category>& unit,
                                                                    urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, C> /*feature*/)
{ return &unit.delta(); }

}  // namespace runir::kr::description_logic::outputs

/// Compiled once per task kind and category in src/kr/description_logic/outputs/semantics/evaluation_instantiations.cpp (brokkr's
/// template rules): the hub (features::read) reaches them through declarations only.
extern template runir::kr::features::Read<runir::kr::features::RelationTag> runir::kr::features::read_feature<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::description_logic::outputs::Units, urd::index_view<runir::kr::description_logic::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::description_logic::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::description_logic::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::RelationTag> runir::kr::features::read_feature<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::description_logic::outputs::Units, urd::index_view<runir::kr::description_logic::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::description_logic::outputs::ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::description_logic::outputs::Units, tyr::LiftedTag>&);

#endif
