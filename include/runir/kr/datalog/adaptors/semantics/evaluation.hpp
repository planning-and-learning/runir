// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_ADAPTORS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_DATALOG_ADAPTORS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/datalog/adaptors/declarations.hpp"
#include "runir/kr/datalog/adaptors/syntax/program_view.hpp"
#include "runir/kr/datalog/semantics/evaluator.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/semantics/bound_values.hpp"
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

namespace runir::kr::datalog::adaptors
{

using ProgramView = urd::index_view<Program, runir::kr::features::Repository>;

/// A program's evaluator in one kind of context (a source's, a target's, a call's).
struct ProgramState
{
    ProgramView program;
    runir::kr::datalog::Evaluator evaluator;
    std::uint64_t epoch = 0;   ///< The state it was evaluated into last (an epoch of its kind of context; 0: none).
    bool initialized = false;  ///< The evaluator maintains what it read before (Delta mode).
    bool exact = false;        ///< Its outputs' deltas are the exact changes from the kind's previous state.
};

/// The programs of one kind of context. A program is evaluated into a state when a feature first reads one of its heads
/// there (bind_inputs), as DL's nodes are on demand; a state is an epoch, which reset_source() / reset_target() advance
/// (a context made again for the same state resumes it, as DL's do).
class ContextState
{
    urd::Store<urd::sequence<std::unique_ptr<ProgramState>>> m_programs;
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
    std::uint64_t epoch = 1;
    bool delta = false;  ///< Programs are updated from their inputs' changes where they are exact.

    void add(ygg::FreeScratchRelations& scratch, ProgramView program)
    {
        if (std::ranges::any_of(m_programs, [&](const auto& state) { return state->program == program; }))
            return;
        auto outputs = urd::Store<urd::sequence<runir::kr::datalog::RelationView>> {};
        for (const auto output : program.outputs())
            outputs.push_back(output);
        auto static_slots = urd::Store<urd::sequence<std::size_t>> {};
        for (const auto slot : program.static_slots())
            static_slots.push_back(slot);
        m_programs.push_back(
            std::make_unique<ProgramState>(ProgramState { program, runir::kr::datalog::Evaluator(scratch, program.program(), outputs, static_slots) }));
    }

    /// The state of a program; a program of no root throws.
    [[nodiscard]] ProgramState& state(urd::index<Program> program) const
    {
        const auto found = std::ranges::find_if(m_programs, [&](const auto& state) { return state->program.index() == program; });
        if (found == m_programs.end())
            throw std::logic_error("Datalog evaluation: the program is not one of the evaluation's.");
        return **found;
    }

    /// Another invocation: the evaluators read their inputs afresh.
    void invalidate() noexcept
    {
        ++epoch;
        for (auto& state : m_programs)
            state->initialized = state->exact = false;
    }

    /// Whether a program is evaluated into the current state.
    [[nodiscard]] bool entered(urd::index<Program> program) const { return state(program).epoch == epoch; }

    /// Evaluates a program into the current state from the features bound to its input slots (`values`). In Delta mode
    /// it is updated from the inputs' changes where it read the previous state and every input it reads knows its
    /// change, and initialized again otherwise (comparing the rows with those read before).
    void enter(urd::index<Program> program, const runir::kr::features::BoundValues& values)
    {
        auto& state = this->state(program);
        auto& evaluator = state.evaluator;
        const auto inputs = state.program.inputs();
        const auto consecutive = delta && state.initialized && state.epoch + 1 == epoch;
        auto updating = consecutive;
        for (std::size_t slot = 0; slot < inputs.size() && updating; ++slot)
            updating = !evaluator.reads(slot) || values.change(inputs[slot]).has_value();
        evaluator.begin(updating);
        for (std::size_t slot = 0; slot < inputs.size(); ++slot)
        {
            if (!evaluator.reads(slot))
                continue;
            if (updating)
                runir::kr::features::for_each_tuple_change(*values.change(inputs[slot]),
                                                           [&](const auto& tuple, bool added) { evaluator.change_row(slot, added, row(tuple)); });
            else
                runir::kr::features::for_each_tuple(values.value(inputs[slot]),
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
        // An initialization after the first compares the rows with those read before: its deltas are exact too.
        state.exact = consecutive && state.initialized;
        state.initialized = state.initialized || delta;
        state.epoch = epoch;
    }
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

    /// A program evaluated into this state (bind_inputs).
    [[nodiscard]] const ProgramState& program(urd::index<Program> program) const
    {
        const auto& result = state().state(program);
        if (result.epoch != m_state->epoch)
            throw std::logic_error("Datalog evaluation: a Datalog feature is read before its program is evaluated into the state.");
        return result;
    }

    [[nodiscard]] runir::kr::description_logic::semantics::Builder& builder() const noexcept { return *m_builder; }
    [[nodiscard]] runir::kr::description_logic::semantics::DenotationRepository& repository() const noexcept { return *m_repository; }
};

/// Whether a Datalog feature's program is evaluated into the state.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
bool inputs_bound(urd::index_view<ConcreteFeature<Category>, C> feature, Context& context)
{ return context.state().entered(feature.program().index()); }

/// Evaluates a Datalog feature's program into the state from the features bound to its input slots.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
void bind_inputs(urd::index_view<ConcreteFeature<Category>, C> feature, const runir::kr::features::BoundValues& values, Context& context)
{ context.state().enter(feature.program().index(), values); }

/// A Datalog feature's value: its head's rows, whether its nullary head has its row, or the least value of its unary head
/// (infinity, the largest value, if it has none).
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    const auto& state = context.program(feature.program().index());
    const auto rows = state.evaluator.result(feature.output());
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
        return rows;
    else
    {
        using Denotation = runir::kr::description_logic::semantics::Denotation<Category>;
        auto result = [&]
        {
            if constexpr (std::same_as<Category, runir::kr::description_logic::BooleanTag>)
                return context.builder().template builder<Denotation>(!std::ranges::empty(rows.rows()));
            else
                return context.builder().template builder<Denotation>(runir::kr::relational::least_value(rows));
        }();
        return context.repository().insert(*result, context.builder().records()).first;
    }
}

/// A Datalog feature's change into the state: its head's delta where its program was updated from the previous state.
// ponytail: a numerical feature reports a change wherever its head's rows changed, even if its least value did not.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, const Context& context)
{
    const auto& state = context.program(feature.program().index());
    if (!state.exact)
        return std::nullopt;
    const auto& delta = state.evaluator.delta(feature.output());
    if constexpr (std::same_as<Category, runir::kr::features::RelationTag>)
        return runir::kr::features::Change<Category>(&delta);
    else
    {
        const auto [added, removed] = delta.change();
        return !std::ranges::empty(added.rows()) || !std::ranges::empty(removed.rows());
    }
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
    ContextState m_source;
    ContextState m_target;
    ContextState m_call;  ///< A call's arguments, evaluated from scratch.

    Context make_context(ContextState& kind)
    { return Context(kind, m_task->description_logic_builder, *m_task->description_logic_denotation_repository); }

public:
    Evaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root> roots) : m_task(&task_context)
    {
        m_source.delta = m_target.delta = std::same_as<Mode, runir::kr::features::DeltaEvaluationTag>;
        for (const auto& root : roots)
            for (auto* kind : { &m_source, &m_target, &m_call })
                kind->add(m_scratch, root.program);
    }

    Evaluation(const Evaluation&) = delete;
    Evaluation& operator=(const Evaluation&) = delete;
    Evaluation(Evaluation&&) = delete;
    Evaluation& operator=(Evaluation&&) = delete;
    ~Evaluation() = default;

    /// Its contexts read no features when made.
    template<typename Visit>
    void for_each_context_feature(Visit&& /*visit*/) const noexcept
    {
    }

    void reset_source() noexcept { ++m_source.epoch; }

    void reset_target() noexcept { ++m_target.epoch; }

    /// Another invocation (module, arguments, caller): the evaluators read their inputs afresh.
    void invalidate() noexcept
    {
        m_source.invalidate();
        m_target.invalidate();
        m_call.invalidate();
    }

    /// Another module's roots: its programs read their inputs afresh.
    void select(std::span<const Root>) noexcept { invalidate(); }

    /// Over a planning state alone (no module's arguments or registers): Datalog features read no state.
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    Context make_source_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, const S&)
    {
        invalidate();
        return Context {};
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_source_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, const S&, const A&, const R&)
    { return make_context(m_source); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_target_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, const S&, const A&, const R&)
    { return make_context(m_target); }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    Context make_call_context(runir::kr::TaskContext<Kind>&, const runir::kr::features::BoundValues&, const S&, const A&, const R&)
    {
        ++m_call.epoch;
        return make_context(m_call);
    }
};


/// Compiled once per task kind in src/kr/datalog/adaptors/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template bool inputs_bound<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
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
extern template bool inputs_bound<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, Context&);
extern template void bind_inputs<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const runir::kr::features::BoundValues&, Context&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, const Context&);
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

}  // namespace runir::kr::datalog::adaptors

#endif
