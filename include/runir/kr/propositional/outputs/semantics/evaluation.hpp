// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_PROPOSITIONAL_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"
#include "runir/kr/propositional/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/scalars.hpp"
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

/// What propositional features read in a state: the state (its atoms, the goal's), their values, evaluated into it on
/// demand, and where a value is interned.
template<tyr::TaskKind Kind>
class Context
{
public:
    using State = runir::kr::features::ScalarState<ConcreteFeature, runir::kr::features::BooleanTag>;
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

    /// The inputs bound in this state.
    [[nodiscard]] runir::kr::features::InputValues& inputs() const noexcept { return m_state->inputs(); }

    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }
};

/// The truth value of a proposition in the state of `context`, its inputs' values read from those bound there.
template<tyr::TaskKind Kind, typename Expression>
bool truth(Expression expression, const Context<Kind>& context)
{
    using Record = urd::view_kind_t<Expression>;
    const auto operand = [&](auto variant) { return std::visit([&](auto view) { return truth<Kind>(view, context); }, variant); };
    if constexpr (std::same_as<Record, Constant>)
        return expression.value();
    else if constexpr (std::same_as<Record, inputs::Input>)
        return static_cast<bool>(runir::kr::features::value(context.inputs().value(expression.identifier())));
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

/// A propositional feature evaluated into the state, once: its expression's truth value.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
const runir::kr::features::ScalarSlot<Category>& enter(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{
    return context.state().template enter<Category>(feature.index(),
                                                    context.builder(),
                                                    context.repository(),
                                                    [&] { return std::visit([&](auto expression) { return truth<Kind>(expression, context); }, feature.expression()); });
}

/// A propositional feature's value: interned.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{ return runir::kr::features::value(enter<Kind>(feature, context), context.repository()); }

/// Whether a propositional feature's value changed from the previous state, where that is known.
template<tyr::TaskKind Kind, OutputCategory Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context<Kind>& context)
{ return runir::kr::features::change(enter<Kind>(feature, context)); }

/// The evaluation of propositional features over states: per kind of context, each feature's value, evaluated when it
/// is first read in a state.
template<typename Kind, typename Mode>
class Evaluation : public runir::kr::features::ScalarEvaluation<Kind, Mode, Context<Kind>>
{
public:
    using runir::kr::features::ScalarEvaluation<Kind, Mode, Context<Kind>>::ScalarEvaluation;
};


/// Compiled once per task kind in src/kr/propositional/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::GroundTag>&);
extern template class Context<tyr::GroundTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context<tyr::LiftedTag>&);
extern template class Context<tyr::LiftedTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::propositional::outputs

#endif
