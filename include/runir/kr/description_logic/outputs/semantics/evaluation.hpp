// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_EVALUATION_HPP_

#include "runir/kr/description_logic/inputs/semantics/bind.hpp"
#include "runir/kr/description_logic/inputs/syntax/inputs.hpp"
#include "runir/kr/description_logic/outputs/declarations.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"
#include "runir/kr/description_logic/semantics/evaluation.hpp"
#include "runir/kr/description_logic/semantics/evaluation_context.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/evaluation_storage.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_decl.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/languages.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"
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

/// The inputs DL features read, per category.
using InputBindings = boost::mp11::mp_apply<
    std::tuple,
    boost::mp11::mp_transform_q<boost::mp11::mp_bind<urd::Store, boost::mp11::mp_bind<urd::sequence, boost::mp11::mp_bind<runir::kr::description_logic::inputs::InputView, boost::mp11::_1>>>,
                                runir::kr::description_logic::CategoryTags>>;

/// The evaluation of DL features over states: the storages their denotations are built in (a source's, a target's,
/// and a call's argument caches), and the roots' incremental graph per kind of source and target context, over that
/// kind's EvaluationState (Full mode: every demanded node initialized per state; Delta: updated from the transition).
/// A call's arguments are evaluated from scratch by the full evaluator.
template<typename Kind, typename Mode>
class Evaluation
{
    static_assert(tyr::TaskKind<Kind> && runir::kr::features::EvaluationModeTag<Mode>);

public:
    using TaskKind = Kind;
    /// A DL feature as a root: its constructor.
    using Root = runir::kr::description_logic::semantics::incremental::EvaluationRoot;

    /// The root a concrete DL feature evaluates through: its constructor.
    template<OutputCategory Category>
    static Root root(urd::index_view<ConcreteFeature<Category>, runir::kr::features::Repository> feature)
    { return std::visit([](auto expression) -> Root { return expression; }, feature.expression()); }

private:
    runir::kr::description_logic::semantics::EvaluationStorage m_storage;
    runir::kr::description_logic::semantics::EvaluationStorage m_target_storage;
    runir::kr::description_logic::semantics::DenotationCaches m_call_caches;
    /// The states of the source, target and call contexts (their epochs, and the inputs bound in them), before the
    /// graphs that evaluate over the first two.
    runir::kr::features::KindStates<runir::kr::features::EvaluationState> m_states;
    runir::kr::description_logic::semantics::incremental::IncrementalEvaluation<Kind> m_source;
    runir::kr::description_logic::semantics::incremental::IncrementalEvaluation<Kind> m_target;
    /// The inputs the selected roots read.
    InputBindings m_bindings;
    runir::kr::TaskContext<Kind>* m_task;

public:
    Evaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root> roots) :
        m_states(std::same_as<Mode, runir::kr::features::DeltaEvaluationTag>),
        m_source(*task_context.search_context->task, roots, *m_states.source()),
        m_target(*task_context.search_context->task, roots, *m_states.target()),
        m_task(&task_context)
    {
    }

    Evaluation(const Evaluation&) = delete;
    Evaluation& operator=(const Evaluation&) = delete;
    Evaluation(Evaluation&&) = delete;
    Evaluation& operator=(Evaluation&&) = delete;
    ~Evaluation() = default;

    auto& caches() noexcept { return m_storage.caches(); }

    auto& target_caches() noexcept { return m_target_storage.caches(); }

    /// A new source state: its denotations and inputs are built again (a full context binds its inputs as it reads
    /// them).
    void reset_source() noexcept
    {
        m_states.reset_source();
        m_call_caches.reset_dynamic();
        m_storage.reset_dynamic();
    }

    /// A new target state: its denotations and inputs are built again.
    void reset_target() noexcept
    {
        m_states.reset_target();
        m_target_storage.reset_dynamic();
    }

    /// Another call: its arguments' inputs are bound again.
    void reset_call() noexcept { m_states.reset_call(); }

    /// Another invocation (module, arguments, caller): the incremental evaluation starts again.
    void invalidate() noexcept { m_states.invalidate(); }

    /// Contexts bind the inputs of `roots` (a module's) from now on.
    void select(std::span<const Root> roots)
    {
        std::apply([](auto&... bindings) { (bindings.clear(), ...); }, m_bindings);
        for (const auto& root : roots)
            runir::kr::description_logic::inputs::for_each_input(
                root,
                [&]<typename Category>(runir::kr::description_logic::inputs::InputView<Category> input)
                {
                    auto& bindings = std::get<boost::mp11::mp_find<runir::kr::description_logic::CategoryTags, Category>::value>(m_bindings);
                    // An input that several roots read is bound once.
                    if (std::ranges::none_of(bindings, [&](const auto& bound) { return bound.identifier() == input.identifier(); }))
                        bindings.push_back(input);
                });
    }

    /// Calls visit(input) with each input the selected roots read: its contexts read them when made, bound before
    /// (source_inputs(), target_inputs(), call_inputs()).
    template<typename Visit>
    void for_each_context_input(Visit&& visit) const
    {
        boost::mp11::mp_for_each<boost::mp11::mp_iota<boost::mp11::mp_size<runir::kr::description_logic::CategoryTags>>>(
            [&](auto position)
            {
                for (const auto input : std::get<position>(m_bindings))
                    visit(input);
            });
    }

    /// The inputs of the next source, target and call context, bound before it is made.
    runir::kr::features::EvaluationState& source_inputs() noexcept { return *m_states.source(); }
    runir::kr::features::EvaluationState& target_inputs() noexcept { return *m_states.target(); }
    runir::kr::features::EvaluationState& call_inputs() noexcept { return *m_states.call(); }

    /// Over a planning state alone (no module's arguments or registers): the inputs are unbound.
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    auto make_source_context(runir::kr::TaskContext<Kind>& task_context, const S& state)
    {
        return m_source.enter(runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), m_storage));
    }

    /// Over a planning state, with the inputs the selected roots read bound (source_inputs()): to features that read a
    /// module's arguments and registers.
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_source_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        return m_source.enter(
            runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), m_storage, m_states.source()->inputs()));
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_target_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        return m_target.enter(
            runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), m_target_storage, m_states.target()->inputs()));
    }

    /// Call argument roots enter task storage directly; their intermediates use the ordinary source storage.
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_call_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        return runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), m_call_caches, m_storage, m_states.call()->inputs());
    }
};



template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C, runir::kr::description_logic::semantics::EvaluationContextConcept<Kind> Context>
runir::kr::features::Value<Category> evaluate(urd::index_view<ConcreteFeature<Category>, C> feature, Context& context)
{
    using runir::kr::description_logic::semantics::evaluate;
    return std::visit([&](auto expression) -> runir::kr::features::Value<Category> { return evaluate<Kind>(expression, context); }, feature.expression());
}

/// Whether a DL context is a delta one (an incremental StateEvaluation): its nodes may hold the exact change of the
/// transition into its state.
template<typename T>
struct IsDeltaContext : std::false_type
{
};

template<tyr::TaskKind Kind, typename Context>
struct IsDeltaContext<runir::kr::description_logic::semantics::incremental::StateEvaluation<Kind, Context>> : std::true_type
{
};

/// A DL feature's change into the current state, where its node was updated from the transition (its delta is
/// exact); none in a full context or where the node was initialized.
template<tyr::TaskKind Kind, runir::kr::features::FeatureTag Category, typename C, typename Context>
std::optional<runir::kr::features::Change<Category>> change(urd::index_view<ConcreteFeature<Category>, C> feature, Context& context)
{
    if constexpr (IsDeltaContext<Context>::value)
        return std::visit(
            [&](auto expression) -> std::optional<runir::kr::features::Change<Category>>
            {
                const auto index = context.graph().index(expression);
                if (!context.exact(index))
                    return std::nullopt;
                return runir::kr::features::Change<Category>(&context.delta(index));
            },
            feature.expression());
    else
        return std::nullopt;
}


/// Compiled once per task kind in src/kr/description_logic/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::GroundTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::GroundTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::GroundTag>>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>&);
extern template runir::kr::features::Value<runir::kr::features::RelationTag> evaluate<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);
extern template std::optional<runir::kr::features::Change<runir::kr::features::RelationTag>> change<tyr::LiftedTag, runir::kr::features::RelationTag, runir::kr::features::Repository, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>>(urd::index_view<ConcreteFeature<runir::kr::features::RelationTag>, runir::kr::features::Repository>, runir::kr::description_logic::semantics::incremental::StateEvaluation<tyr::LiftedTag, runir::kr::description_logic::semantics::StateEvaluationContext<tyr::LiftedTag>>&);

}  // namespace runir::kr::description_logic::outputs

#endif
