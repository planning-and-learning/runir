// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_ADAPTORS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_ARITHMETIC_ADAPTORS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/arithmetic/adaptors/declarations.hpp"
#include "runir/kr/arithmetic/adaptors/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/semantics/operations.hpp"
#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/scalars.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/propositional/semantics/operations.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <memory>
#include <optional>
#include <stdexcept>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::arithmetic::adaptors
{

/// What arithmetic features read in a state: their values, evaluated into it on demand, and where a value is interned.
class Context
{
public:
    using State = runir::kr::features::ScalarState<runir::kr::description_logic::BooleanTag, runir::kr::description_logic::NumericalTag>;

private:
    std::shared_ptr<State> m_state;
    runir::kr::description_logic::semantics::Builder* m_builder;
    runir::kr::description_logic::semantics::DenotationRepository* m_repository;

public:
    Context(std::shared_ptr<State> state,
            runir::kr::description_logic::semantics::Builder& builder,
            runir::kr::description_logic::semantics::DenotationRepository& repository) :
        m_state(std::move(state)),
        m_builder(&builder),
        m_repository(&repository)
    {
    }

    /// Over a state alone: its arithmetic features are evaluated there only.
    Context(runir::kr::description_logic::semantics::Builder& builder, runir::kr::description_logic::semantics::DenotationRepository& repository) :
        Context(std::make_shared<State>(), builder, repository)
    {
    }

    /// One kind of context of an evaluation (ScalarEvaluation).
    template<tyr::TaskKind Kind, typename S>
    Context(std::shared_ptr<State> state, runir::kr::TaskContext<Kind>& task_context, const S& /*planning_state*/) :
        Context(std::move(state), task_context.description_logic_builder, *task_context.description_logic_denotation_repository)
    {
    }

    [[nodiscard]] State& state() const noexcept { return *m_state; }

    /// A feature evaluated into this state (bind_inputs).
    template<ArithmeticCategory Category>
    [[nodiscard]] const runir::kr::features::ScalarSlot<Category>& slot(urd::index<ConcreteFeature<Category>> feature) const
    {
        const auto& result = m_state->template slot<Category>(feature);
        if (result.epoch != m_state->epoch)
            throw std::logic_error("Arithmetic evaluation: an arithmetic feature is read before it is evaluated into the state.");
        return result;
    }

    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }
};

/// The number an operand (a term of any record) denotes (defined below).
template<typename Operand>
ygg::uint_t operand_value(Operand operand, const runir::kr::features::BoundValues& values);

/// The number a term denotes, its inputs' values read from `values` (the features bound to them).
template<typename Term>
ygg::uint_t term_value(Term term, const runir::kr::features::BoundValues& values)
{
    using Record = urd::view_kind_t<Term>;
    if constexpr (std::same_as<Record, Constant>)
        return term.value();
    else if constexpr (std::same_as<Record, Input>)
        return static_cast<ygg::uint_t>(runir::kr::features::value(values.value(term.feature())));
    else
        return runir::kr::arithmetic::apply(term.operation(), operand_value(term.left_operand(), values), operand_value(term.right_operand(), values));
}

template<typename Operand>
ygg::uint_t operand_value(Operand operand, const runir::kr::features::BoundValues& values)
{ return std::visit([&](auto term) { return term_value(term, values); }, operand); }

/// The value of an arithmetic feature's expression: a term's number, an arithmetic atom's truth value.
template<typename Expression>
auto value_of(Expression expression, const runir::kr::features::BoundValues& values)
{
    using Record = urd::view_kind_t<Expression>;
    if constexpr (std::same_as<Record, BinaryOperator<runir::kr::propositional::ComparisonOperatorKind>>)
        return runir::kr::propositional::apply(expression.operation(),
                                               operand_value(expression.left_operand(), values),
                                               operand_value(expression.right_operand(), values));
    else
        return term_value(expression, values);
}

/// Whether an arithmetic feature is evaluated into the state.
template<tyr::TaskKind Kind, ArithmeticCategory Category, typename C>
bool inputs_bound(urd::index_view<ConcreteFeature<Category>, C> feature, Context& language_context)
{ return language_context.state().template entered<Category>(feature.index()); }

/// Evaluates an arithmetic feature into the state: its expression over its operands' values (`values`), interned; in
/// Delta mode whether it changed from the previous state.
template<tyr::TaskKind Kind, ArithmeticCategory Category, typename C>
void bind_inputs(urd::index_view<ConcreteFeature<Category>, C> feature, const runir::kr::features::BoundValues& values, Context& language_context)
{
    using Denotation = runir::kr::description_logic::semantics::Denotation<Category>;
    using Result = std::conditional_t<std::same_as<Category, runir::kr::description_logic::BooleanTag>, bool, ygg::uint_t>;
    const auto value = std::visit([&](auto expression) { return static_cast<Result>(value_of(expression, values)); }, feature.expression());
    auto& builder = language_context.builder();
    auto result = builder.template builder<Denotation>(value);
    language_context.state().template assign<Category>(feature.index(), language_context.repository().insert(*result, builder.records()).first.index());
}

/// An arithmetic feature's value: interned.
template<tyr::TaskKind Kind, ArithmeticCategory Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{ return context.repository().view(context.slot(feature.index()).value); }

/// Whether an arithmetic feature's value changed from the previous state, where it was evaluated there.
template<tyr::TaskKind Kind, ArithmeticCategory Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    const auto& slot = context.slot(feature.index());
    if (!slot.exact)
        return std::nullopt;
    return slot.changed;
}

/// The evaluation of arithmetic features over states: per kind of context, each feature's value, evaluated when it is
/// first read in a state.
template<typename Kind, typename Mode>
class Evaluation : public runir::kr::features::ScalarEvaluation<Kind, Mode, Context>
{
public:
    using runir::kr::features::ScalarEvaluation<Kind, Mode, Context>::ScalarEvaluation;
};


/// Compiled once per task kind in src/kr/arithmetic/adaptors/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::GroundTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::description_logic::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::NumericalTag>> change<tyr::LiftedTag, runir::kr::description_logic::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::arithmetic::adaptors

#endif
