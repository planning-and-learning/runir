// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_ADAPTORS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_PROPOSITIONAL_ADAPTORS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/scalars.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/propositional/adaptors/declarations.hpp"
#include "runir/kr/propositional/adaptors/syntax/feature_view.hpp"
#include "runir/kr/propositional/semantics/operations.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <memory>
#include <optional>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <variant>

namespace runir::kr::propositional::adaptors
{

/// What propositional features read in a state: the state (its atoms, the goal's), their values, evaluated into it on
/// demand, and where a value is interned.
template<tyr::TaskKind Kind>
class Context
{
public:
    using State = runir::kr::features::ScalarState<runir::kr::description_logic::BooleanTag>;
    /// The planning state, shared (one type per task kind).
    using PlanningState = tyr::planning::SharedStateBuilderView<Kind>;

private:
    std::shared_ptr<State> m_state;
    PlanningState m_planning_state;
    runir::kr::description_logic::semantics::Builder* m_builder;
    runir::kr::description_logic::semantics::DenotationRepository* m_repository;

public:
    Context(std::shared_ptr<State> state,
            PlanningState planning_state,
            runir::kr::description_logic::semantics::Builder& builder,
            runir::kr::description_logic::semantics::DenotationRepository& repository) :
        m_state(std::move(state)),
        m_planning_state(std::move(planning_state)),
        m_builder(&builder),
        m_repository(&repository)
    {
    }

    /// Over a state alone: its propositional features are evaluated there only.
    Context(PlanningState planning_state,
            runir::kr::description_logic::semantics::Builder& builder,
            runir::kr::description_logic::semantics::DenotationRepository& repository) :
        Context(std::make_shared<State>(), std::move(planning_state), builder, repository)
    {
    }

    /// One kind of context of an evaluation (ScalarEvaluation).
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context(std::shared_ptr<State> state, runir::kr::TaskContext<Kind>& task_context, const S& planning_state) :
        Context(std::move(state), urd::unpacked(planning_state), task_context.description_logic_builder, *task_context.description_logic_denotation_repository)
    {
    }

    [[nodiscard]] State& state() const noexcept { return *m_state; }
    [[nodiscard]] const PlanningState& planning_state() const noexcept { return m_planning_state; }

    /// A feature evaluated into this state (bind_inputs).
    [[nodiscard]] const runir::kr::features::ScalarSlot<runir::kr::description_logic::BooleanTag>&
    slot(urd::index<ConcreteFeature<runir::kr::description_logic::BooleanTag>> feature) const
    {
        const auto& result = m_state->template slot<runir::kr::description_logic::BooleanTag>(feature);
        if (result.epoch != m_state->epoch)
            throw std::logic_error("Propositional evaluation: a propositional feature is read before it is evaluated into the state.");
        return result;
    }

    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }
};

/// The truth value of a proposition in the state of `context`, its inputs' values read from `values` (the features bound
/// to them).
template<tyr::TaskKind Kind, typename Expression>
bool truth(Expression expression, const runir::kr::features::BoundValues& values, const Context<Kind>& context)
{
    using Record = urd::view_kind_t<Expression>;
    const auto operand = [&](auto variant) { return std::visit([&](auto view) { return truth<Kind>(view, values, context); }, variant); };
    if constexpr (std::same_as<Record, Constant>)
        return expression.value();
    else if constexpr (std::same_as<Record, Input>)
        return static_cast<bool>(runir::kr::features::value(values.value(expression.feature())));
    else if constexpr (std::same_as<Record, Not>)
        return !operand(expression.operand());
    else if constexpr (std::same_as<Record, BinaryOperator<LogicalOperatorKind>>)
        return apply(expression.operation(), operand(expression.left_operand()), operand(expression.right_operand()));
    else if constexpr (std::same_as<Record, BinaryOperator<ComparisonOperatorKind>>)
        return apply(expression.operation(),
                     static_cast<ygg::uint_t>(operand(expression.left_operand())),
                     static_cast<ygg::uint_t>(operand(expression.right_operand())));
    else
    {
        using Tag = typename Record::Tag;
        using T = runir::kr::description_logic::TagFactKind<Tag>;
        if constexpr (runir::kr::description_logic::is_atomic_state_tag_v<Tag>)
        {
            auto atoms = context.planning_state().atoms(expression.predicate());
            const auto holds = atoms.begin() != atoms.end();
            return expression.polarity() ? holds : !holds;
        }
        else
        {
            auto atoms = context.planning_state().context().task()->task().goal().template atoms<T>(expression.polarity(), expression.predicate());
            return atoms.begin() != atoms.end();
        }
    }
}

/// Whether a propositional feature is evaluated into the state.
template<tyr::TaskKind Kind, PropositionalCategory Category, typename C>
bool inputs_bound(urd::index_view<ConcreteFeature<Category>, C> feature, Context<Kind>& language_context)
{ return language_context.state().template entered<Category>(feature.index()); }

/// Evaluates a propositional feature into the state: its expression over its operands' values (`values`), interned; in
/// Delta mode whether it changed from the previous state.
template<tyr::TaskKind Kind, PropositionalCategory Category, typename C>
void bind_inputs(urd::index_view<ConcreteFeature<Category>, C> feature, const runir::kr::features::BoundValues& values, Context<Kind>& language_context)
{
    const auto value = std::visit([&](auto expression) { return truth<Kind>(expression, values, language_context); }, feature.expression());
    using Denotation = runir::kr::description_logic::semantics::Denotation<Category>;
    auto& builder = language_context.builder();
    auto result = builder.template builder<Denotation>(value);
    language_context.state().template assign<Category>(feature.index(), language_context.repository().insert(*result, builder.records()).first.index());
}

/// A propositional feature's value: interned.
template<tyr::TaskKind Kind, PropositionalCategory Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{ return context.repository().view(context.slot(feature.index()).value); }

/// Whether a propositional feature's value changed from the previous state, where it was evaluated there.
template<tyr::TaskKind Kind, PropositionalCategory Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{
    const auto& slot = context.slot(feature.index());
    if (!slot.exact)
        return std::nullopt;
    return slot.changed;
}

/// The evaluation of propositional features over states: per kind of context, each feature's value, evaluated when it
/// is first read in a state.
template<typename Kind, typename Mode>
class Evaluation : public runir::kr::features::ScalarEvaluation<Kind, Mode, Context<Kind>>
{
public:
    using runir::kr::features::ScalarEvaluation<Kind, Mode, Context<Kind>>::ScalarEvaluation;
};


/// Compiled once per task kind in src/kr/propositional/adaptors/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template bool inputs_bound<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context<tyr::GroundTag>&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context<tyr::GroundTag>&);
extern template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::GroundTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template class Context<tyr::GroundTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, Context<tyr::LiftedTag>&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context<tyr::LiftedTag>&);
extern template runir::kr::features::Value<runir::kr::description_logic::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::description_logic::BooleanTag>> change<tyr::LiftedTag, runir::kr::description_logic::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::description_logic::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template class Context<tyr::LiftedTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::propositional::adaptors

#endif
