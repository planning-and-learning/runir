// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_ARITHMETIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/arithmetic/outputs/declarations.hpp"
#include "runir/kr/arithmetic/outputs/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/semantics/operations.hpp"
#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/arithmetic/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/syntax/repository.hpp"
#include "runir/kr/features/semantics/units.hpp"
#include "runir/kr/features/semantics/values.hpp"

#include <concepts>
#include <memory>
#include <optional>
#include <stdexcept>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::arithmetic::outputs
{

template<OutputCategory Category>
using Key = urd::index_view<ConcreteFeature<Category>, runir::kr::features::Repository>;

template<OutputCategory Category>
using Unit = runir::kr::features::Unit<Category, Key<Category>>;

using Units = runir::kr::features::Units<Categories, Key, Unit>;

template<tyr::TaskKind Kind>
using Context = runir::kr::features::UnitContext<Units, Kind>;

/// The number an operand (a term of any record) denotes (defined below).
template<typename Operand>
ygg::uint_t operand_value(Operand operand, const runir::kr::features::InputValues& values);

/// The number a term denotes, its inputs' values read from `values` (those bound in the state).
template<typename Term>
ygg::uint_t term_value(Term term, const runir::kr::features::InputValues& values)
{
    using Record = urd::view_kind_t<Term>;
    if constexpr (std::same_as<Record, Constant>)
        return term.value();
    else if constexpr (std::same_as<Record, inputs::Input>)
        return static_cast<ygg::uint_t>(values.value(term.identifier()));
    else
        return runir::kr::arithmetic::apply(term.operation(), operand_value(term.left_operand(), values), operand_value(term.right_operand(), values));
}

template<typename Operand>
ygg::uint_t operand_value(Operand operand, const runir::kr::features::InputValues& values)
{ return std::visit([&](auto term) { return term_value(term, values); }, operand); }

/// The value of an arithmetic feature's expression: a term's number, an arithmetic atom's truth value.
template<typename Expression>
auto value_of(Expression expression, const runir::kr::features::InputValues& values)
{
    using Record = urd::view_kind_t<Expression>;
    if constexpr (std::same_as<Record, BinaryOperator<ComparisonOperatorKind>>)
        return apply(expression.operation(),
                                               operand_value(expression.left_operand(), values),
                                               operand_value(expression.right_operand(), values));
    else
        return term_value(expression, values);
}

/// An arithmetic feature's unit is its own.
template<OutputCategory Category>
Key<Category> key(Key<Category> feature)
{ return feature; }

/// Static as its feature (is_static of its concrete feature).
template<OutputCategory Category>
bool is_static(const Unit<Category>& unit)
{ return is_static(unit.key); }

/// An arithmetic feature's value: its expression over its inputs' values.
template<tyr::TaskKind Kind, OutputCategory Category>
void initialize(Unit<Category>& unit, Context<Kind>& language_context)
{
    const auto& context = language_context.second;
    using Result = std::conditional_t<std::same_as<Category, runir::kr::features::BooleanTag>, bool, ygg::uint_t>;
    unit.value = std::visit([&](auto expression) { return static_cast<Result>(value_of(expression, context.inputs())); }, unit.key.expression());
}

}  // namespace runir::kr::arithmetic::outputs

/// Compiled once per task kind and category in src/kr/arithmetic/outputs/semantics/evaluation_instantiations.cpp (brokkr's
/// template rules): the hub (features::read) reaches them through declarations only.
extern template runir::kr::features::Read<runir::kr::features::BooleanTag> runir::kr::features::read_feature<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::arithmetic::outputs::Units, urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::arithmetic::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::NumericalTag> runir::kr::features::read_feature<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::arithmetic::outputs::Units, urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::arithmetic::outputs::Units, tyr::GroundTag>&);
extern template runir::kr::features::Read<runir::kr::features::BooleanTag> runir::kr::features::read_feature<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::arithmetic::outputs::Units, urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::arithmetic::outputs::Units, tyr::LiftedTag>&);
extern template runir::kr::features::Read<runir::kr::features::NumericalTag> runir::kr::features::read_feature<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::arithmetic::outputs::Units, urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>>(urd::index_view<runir::kr::arithmetic::outputs::ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, runir::kr::features::UnitContext<runir::kr::arithmetic::outputs::Units, tyr::LiftedTag>&);

#endif
