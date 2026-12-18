// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_PROPOSITIONAL_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/propositional/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/propositional/outputs/declarations.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_view.hpp"
#include "runir/kr/propositional/semantics/operations.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <memory>
#include <optional>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::propositional::outputs
{

template<OutputCategory Category>
using Key = urd::index_view<ConcreteFeature<Category>, runir::kr::features::Repository>;

template<OutputCategory Category>
using Unit = runir::kr::features::Unit<Category, Key<Category>>;

using Units = runir::kr::features::Units<Categories, Key, Unit>;

template<tyr::TaskKind Kind>
using Context = runir::kr::features::UnitContext<Units, Kind>;

/// The truth value of a proposition in the state of `context`, its inputs' values read from those bound there.
template<tyr::TaskKind Kind, typename Expression>
bool truth(Expression expression, const runir::kr::features::Context<Kind>& context)
{
    using Record = urd::view_kind_t<Expression>;
    const auto operand = [&](auto variant) { return std::visit([&](auto view) { return truth<Kind>(view, context); }, variant); };
    if constexpr (std::same_as<Record, Constant>)
        return expression.value();
    else if constexpr (std::same_as<Record, inputs::Input>)
        return static_cast<bool>(context.inputs().value(expression.identifier()));
    else if constexpr (std::same_as<Record, Not>)
        return !operand(expression.operand());
    else if constexpr (std::same_as<Record, BinaryOperator<LogicalOperatorKind>>)
        return apply(expression.operation(), operand(expression.left_operand()), operand(expression.right_operand()));
    else if constexpr (std::same_as<Record, BinaryOperator<ComparisonOperatorKind>>)
        return apply(expression.operation(), operand(expression.left_operand()), operand(expression.right_operand()));
    else
    {
        using Tag = typename Record::Tag;
        using T = runir::kr::propositional::TagFactKind<Tag>;
        if constexpr (runir::kr::propositional::is_atomic_state_tag_v<Tag>)
        {
            auto atoms = context.state().atoms(expression.predicate());
            return atoms.begin() != atoms.end();
        }
        else
        {
            auto atoms = context.state().context().task()->task().goal().template atoms<T>(expression.polarity(), expression.predicate());
            return atoms.begin() != atoms.end();
        }
    }
}

/// A propositional feature's unit is its own.
template<OutputCategory Category>
Key<Category> key(Key<Category> feature)
{ return feature; }

/// Static as its feature (is_static of its concrete feature).
template<OutputCategory Category>
bool is_static(const Unit<Category>& unit)
{ return is_static(unit.key); }

/// A propositional feature's value: its expression's truth value.
template<tyr::TaskKind Kind, OutputCategory Category>
void initialize(Unit<Category>& unit, Context<Kind>& language_context)
{
    const auto& context = language_context.second;
    unit.value = std::visit([&](auto expression) { return truth<Kind>(expression, context); }, unit.key.expression());
}

}  // namespace runir::kr::propositional::outputs

/// Compiled once per task kind and category in src/kr/propositional/outputs/semantics/evaluation_instantiations.cpp (brokkr's
/// template rules): the hub (features::read) reaches them through declarations only.
extern template runir::kr::features::Read<runir::kr::features::BooleanTag> runir::kr::features::read_feature<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::propositional::outputs::Units, urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::propositional::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::BooleanTag> runir::kr::features::read_feature<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::propositional::outputs::Units, urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::propositional::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::propositional::outputs::Units, tyr::LiftedTag>&);

#endif
