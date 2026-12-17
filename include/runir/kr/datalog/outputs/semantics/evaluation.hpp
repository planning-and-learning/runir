// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_DATALOG_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/datalog/outputs/declarations.hpp"
#include "runir/kr/datalog/outputs/syntax/feature_view.hpp"
#include "runir/kr/datalog/semantics/incremental/evaluator.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/datalog/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/values.hpp>

namespace runir::kr::policy
{
class Repository;
}

namespace runir::kr::datalog::outputs
{

using ProgramView = urd::index_view<Program, runir::kr::features::Repository>;

/// A program's evaluator in one kind of context (a source's, a target's, a call's).
struct ProgramState
{
    runir::kr::datalog::incremental::Evaluator evaluator;
    runir::kr::features::Stamp stamp;  ///< Its outputs' deltas are exact where the stamp's is.
};

/// The programs of one kind of context, and the Boolean and numerical heads read there. A program is evaluated into a
/// state when a feature first reads one of its heads there; a context made again for the same state resumes it.
class ContextState : public runir::kr::features::ScalarState<ConcreteFeature, runir::kr::features::BooleanTag, runir::kr::features::NumericalTag>
{
    urd::Store<urd::map<urd::index<Program>, ProgramState>, urd::dense, urd::stable_refs> m_programs;
    urd::Store<urd::sequence<ygg::uint_t>> m_row;  ///< The input row being read.

    template<typename Values>
    std::span<const ygg::uint_t> row(const Values& values)
    {
        m_row.clear();
        for (const auto value : values)
            m_row.push_back(ygg::decode_value<ygg::uint_t>(value));
        return std::span<const ygg::uint_t>(m_row);
    }

public:
    void add(ygg::FreeScratchRelations& scratch, ProgramView program)
    {
        if (m_programs.contains(program.index()))
            return;
        auto outputs = urd::Store<urd::sequence<runir::kr::datalog::RelationSymbolView>> {};
        for (const auto output : program.outputs())
            outputs.push_back(output);
        auto static_slots = urd::Store<urd::sequence<std::size_t>> {};
        for (const auto slot : program.static_slots())
            static_slots.push_back(slot);
        m_programs.try_emplace(program.index(), ProgramState { runir::kr::datalog::incremental::Evaluator(scratch, program.program(), outputs, static_slots), {} });
    }

    /// A program evaluated into the current state, once, from the values bound to its input slots' inputs. In Delta
    /// mode it is updated from the inputs' changes where it read the previous state and every input it reads knows its
    /// change, and initialized again otherwise (comparing the rows with those read before: its deltas are exact too).
    /// A program of no root throws.
    const ProgramState& enter(ProgramView program)
    {
        if (!m_programs.contains(program.index()))
            throw std::logic_error("Datalog evaluation: the program is not one of the evaluation's.");
        auto& state = m_programs.at(program.index());
        if (current(state.stamp))
            return state;
        const auto& values = inputs();
        auto& evaluator = state.evaluator;
        const auto slots = program.inputs();
        const auto exact = consecutive(state.stamp);
        auto updating = exact;
        for (std::size_t slot = 0; slot < slots.size() && updating; ++slot)
            updating = !evaluator.reads(slot) || values.change(slots[slot].identifier()).has_value();
        evaluator.begin(updating);
        for (std::size_t slot = 0; slot < slots.size(); ++slot)
        {
            if (!evaluator.reads(slot))
                continue;
            if (updating)
                runir::kr::features::for_each_tuple_change(*values.change(slots[slot].identifier()),
                                                           [&](const auto& tuple, bool added) { evaluator.change_row(slot, added, row(tuple)); });
            else
                runir::kr::features::for_each_tuple(values.value(slots[slot].identifier()),
                                                    [&](const auto& tuple)
                                                    {
                                                        evaluator.input_row(slot, row(tuple));
                                                        return true;
                                                    });
        }
        if (updating)
            evaluator.finish_update();
        else if (delta)
            evaluator.finish_initialize();
        else
            evaluator.finish_evaluate();
        EvaluationState::enter(state.stamp, exact);
        return state;
    }

    using ScalarState::enter;
};

/// What Datalog features read in a state: their programs, evaluated into it on demand, and where a Boolean or numerical
/// value is interned.
class Context
{
    ContextState* m_state = nullptr;
    runir::kr::description_logic::semantics::Builder* m_builder = nullptr;
    runir::kr::description_logic::semantics::DenotationRepository* m_repository = nullptr;

public:
    /// Over no module: reading a Datalog feature throws (its inputs are unbound).
    Context() = default;

    Context(ContextState& state,
            runir::kr::description_logic::semantics::Builder& builder,
            runir::kr::description_logic::semantics::DenotationRepository& repository) :
        m_state(&state),
        m_builder(&builder),
        m_repository(&repository)
    {
    }

    [[nodiscard]] ContextState& state() const
    {
        if (!m_state)
            throw std::logic_error("Datalog evaluation: a Datalog feature is read outside a module's state.");
        return *m_state;
    }

    /// The inputs bound in this state.
    [[nodiscard]] runir::kr::features::InputValues& inputs() const { return state().inputs(); }

    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }
};

/// A Boolean or numerical Datalog feature evaluated into the state, once: whether its nullary head has its row, or the
/// least value of its unary head (infinity, the largest value, if it has none).
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
const runir::kr::features::ScalarSlot<Category>& enter(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    return context.state().template enter<Category>(feature.index(),
                                                    context.builder(),
                                                    context.repository(),
                                                    [&]
                                                    {
                                                        const auto rows = context.state().enter(feature.program()).evaluator.result(feature.output());
                                                        if constexpr (std::same_as<Category, runir::kr::features::BooleanTag>)
                                                            return !std::ranges::empty(rows.rows());
                                                        else
                                                            return runir::kr::relational::least_value(rows);
                                                    });
}

/// A Datalog feature's value: its head's rows, or its Boolean or numerical value (interned).
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
        return context.state().enter(feature.program()).evaluator.result(feature.output());
    else
        return runir::kr::features::value(enter<Kind>(feature, context), context.repository());
}

/// A Datalog feature's change into the state: its head's delta where its program was updated from the previous state, or
/// whether its Boolean or numerical value changed.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
    {
        const auto& state = context.state().enter(feature.program());
        if (!state.stamp.exact)
            return std::nullopt;
        return runir::kr::features::Change<Category>(&state.evaluator.delta(feature.output()));
    }
    else
        return runir::kr::features::change(enter<Kind>(feature, context));
}

/// The evaluation of Datalog features over states: per kind of context, one evaluator per program of the roots, which
/// evaluates its program into a state when a feature first reads one of its heads there. In Delta mode an evaluator is
/// updated from the changes its inputs' languages report.
template<typename Kind, typename Mode>
class Evaluation
{
    static_assert(tyr::TaskKind<Kind> && runir::kr::features::EvaluationModeTag<Mode>);

public:
    using TaskKind = Kind;

    /// A Datalog feature as a root: its program.
    struct Root
    {
        ProgramView program;
    };

    template<runir::kr::features::FeatureTag Category, typename C>
    static Root root(urd::index_view<ConcreteFeature<Category>, C> feature)
    { return Root { feature.program() }; }

private:
    runir::kr::TaskContext<Kind>* m_task;
    ygg::FreeScratchRelations m_scratch;  ///< The evaluators' results; outlives them (declared first).
    runir::kr::features::KindStates<ContextState> m_states;

    Context make_context(const std::shared_ptr<ContextState>& kind)
    { return Context(*kind, m_task->description_logic_builder, *m_task->description_logic_denotation_repository); }

public:
    Evaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root> roots) :
        m_task(&task_context),
        m_states(std::same_as<Mode, runir::kr::features::DeltaEvaluationTag>)
    {
        for (const auto& root : roots)
            for (const auto* kind : { &m_states.source(), &m_states.target(), &m_states.call() })
                (*kind)->add(m_scratch, root.program);
    }

    Evaluation(const Evaluation&) = delete;
    Evaluation& operator=(const Evaluation&) = delete;
    Evaluation(Evaluation&&) = delete;
    Evaluation& operator=(Evaluation&&) = delete;
    ~Evaluation() = default;

    /// Its contexts read no inputs when made: each binds an input as a feature reads it.
    template<typename Visit>
    void for_each_context_input(Visit&& /*visit*/) const noexcept
    {
    }

    void reset_source() noexcept { m_states.reset_source(); }
    void reset_target() noexcept { m_states.reset_target(); }
    void reset_call() noexcept { m_states.reset_call(); }

    /// Another invocation (module, arguments, caller): the evaluators read their inputs afresh.
    void invalidate() noexcept { m_states.invalidate(); }

    /// Another module's roots: its programs read their inputs afresh.
    void select(std::span<const Root>) noexcept { invalidate(); }

    /// Over a planning state alone (no module's arguments or registers): Datalog features read no state.
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context make_source_context(runir::kr::TaskContext<Kind>&, const S&)
    {
        invalidate();
        return Context {};
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_source_context(runir::kr::TaskContext<Kind>&, const S&, const A&, const R&)
    { return make_context(m_states.source()); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_target_context(runir::kr::TaskContext<Kind>&, const S&, const A&, const R&)
    { return make_context(m_states.target()); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_call_context(runir::kr::TaskContext<Kind>&, const S&, const A&, const R&)
    {
        return make_context(m_states.call());
    }
};


/// Compiled once per task kind in src/kr/datalog/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::GroundTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::GroundTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::BooleanTag> evaluate<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::BooleanTag>> change<tyr::LiftedTag, runir::kr::features::BooleanTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::BooleanTag>, runir::kr::features::Repository>, const Context&);
extern template runir::kr::features::Value<runir::kr::features::NumericalTag> evaluate<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::NumericalTag>> change<tyr::LiftedTag, runir::kr::features::NumericalTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::NumericalTag>, runir::kr::features::Repository>, const Context&);
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::datalog::outputs

#endif
