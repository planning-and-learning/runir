// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_ARITHMETIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/arithmetic/outputs/declarations.hpp"
#include "runir/kr/arithmetic/outputs/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/semantics/operations.hpp"
#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/arithmetic/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/scalars.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <memory>
#include <optional>
#include <stdexcept>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::arithmetic::outputs
{

/// The state of a kind of context of arithmetic features: their values, by concrete feature.
using State = runir::kr::features::ScalarState<ConcreteFeature, runir::kr::features::BooleanTag, runir::kr::features::NumericalTag>;

/// What arithmetic features read in a state.
using Context = runir::kr::features::ScalarContext<State>;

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
        return static_cast<ygg::uint_t>(runir::kr::features::value(values.value(term.identifier())));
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

/// An arithmetic feature evaluated into the state, once: its expression over its inputs' values.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
const runir::kr::features::ScalarSlot<Category>& enter(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    using Result = std::conditional_t<std::same_as<Category, runir::kr::features::BooleanTag>, bool, ygg::uint_t>;
    return context.state().template enter<Category>(
        feature.index(),
        context.builder(),
        context.repository(),
        [&] { return std::visit([&](auto expression) { return static_cast<Result>(value_of(expression, context.inputs())); }, feature.expression()); });
}

/// An arithmetic feature's value: interned.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{ return runir::kr::features::value(enter<Kind>(feature, context), context.repository()); }

/// Whether an arithmetic feature's value changed from the previous state, where that is known.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{ return runir::kr::features::change(enter<Kind>(feature, context)); }

/// The evaluation of arithmetic features over states: per kind of context, each feature's value, evaluated when it is
/// first read in a state.
template<typename Kind, typename Mode>
class Evaluation : public runir::kr::features::ScalarEvaluation<Kind, Mode, Context>
{
public:
    using runir::kr::features::ScalarEvaluation<Kind, Mode, Context>::ScalarEvaluation;
};


/// Compiled once per task kind in src/kr/arithmetic/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::arithmetic::outputs

#endif
