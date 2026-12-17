// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_LANGUAGE_EVALUATION_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_LANGUAGE_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation_policy.hpp"
#include "runir/kr/description_logic/semantics/evaluation_storage.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/description_logic/outputs/declarations.hpp"
#include "runir/kr/description_logic/inputs/semantics/bind.hpp"
#include "runir/kr/features/semantics/evaluation_state.hpp"
#include "runir/kr/description_logic/inputs/syntax/inputs.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <concepts>
#include <optional>
#include <span>
#include <tuple>
#include <stdexcept>
#include <type_traits>
#include <tyr/planning/states/state_view_concepts.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>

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
/// and a call's argument caches) and the evaluation policy of the mode (Full: each state from scratch; Delta: the
/// roots' incremental graph).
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
    using Policy = std::conditional_t<std::same_as<Mode, runir::kr::features::FullEvaluationTag>,
                                      runir::kr::description_logic::semantics::FullEvaluationPolicy<Kind>,
                                      runir::kr::description_logic::semantics::DeltaEvaluationPolicy<Kind>>;

    runir::kr::description_logic::semantics::EvaluationStorage m_storage;
    runir::kr::description_logic::semantics::EvaluationStorage m_target_storage;
    runir::kr::description_logic::semantics::DenotationCaches m_call_caches;
    Policy m_policy;
    /// The inputs the selected roots read, and those bound for the latest source, target and call context.
    InputBindings m_bindings;
    runir::kr::features::EvaluationState m_source;
    runir::kr::features::EvaluationState m_target;
    runir::kr::features::EvaluationState m_call;
    runir::kr::TaskContext<Kind>* m_task;

public:
    Evaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root> roots) :
        m_storage(*task_context.description_logic_denotation_repository),
        m_target_storage(*task_context.description_logic_denotation_repository),
        m_policy(*task_context.search_context->task, roots),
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
        m_source.inputs().clear();
        m_call_caches.reset_dynamic();
        m_storage.reset_dynamic();
        m_policy.reset_source();
    }

    /// A new target state: its denotations and inputs are built again.
    void reset_target() noexcept
    {
        m_target.inputs().clear();
        m_target_storage.reset_dynamic();
        m_policy.reset_target();
    }

    /// Another call: its arguments' inputs are bound again.
    void reset_call() noexcept { m_call.inputs().clear(); }

    /// Another invocation (module, arguments, caller): the incremental evaluation starts again.
    void invalidate() noexcept { m_policy.invalidate(); }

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
    runir::kr::features::EvaluationState& source_inputs() noexcept { return m_source; }
    runir::kr::features::EvaluationState& target_inputs() noexcept { return m_target; }
    runir::kr::features::EvaluationState& call_inputs() noexcept { return m_call; }

    /// Over a planning state alone (no module's arguments or registers): the inputs are unbound.
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    auto make_source_context(runir::kr::TaskContext<Kind>& task_context, const S& state)
    {
        return m_policy.make_source_context(runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), task_context.description_logic_builder, m_storage));
    }

    /// Over a planning state, with the inputs the selected roots read bound (source_inputs()): to features that read a
    /// module's arguments and registers.
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_source_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        return m_policy.make_source_context(
            runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), task_context.description_logic_builder, m_storage, m_source.inputs()));
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_target_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        return m_policy.make_target_context(
            runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), task_context.description_logic_builder, m_target_storage, m_target.inputs()));
    }

    /// Call argument roots enter task storage directly; their intermediates use the ordinary source storage.
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_call_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        return runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state),
                                                                         task_context.description_logic_builder,
                                                                         m_call_caches,
                                                                         *task_context.description_logic_denotation_repository,
                                                                         m_storage,
                                                                         m_call.inputs());
    }
};


/// Compiled once per task kind in src/kr/description_logic/outputs/semantics/evaluation_instantiations.cpp (brokkr's template rules): the driver (features::evaluate)
/// reaches them through declarations only.
extern template class Evaluation<tyr::GroundTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::GroundTag, runir::kr::features::DeltaEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::FullEvaluationTag>;
extern template class Evaluation<tyr::LiftedTag, runir::kr::features::DeltaEvaluationTag>;

}  // namespace runir::kr::description_logic::outputs

#endif
