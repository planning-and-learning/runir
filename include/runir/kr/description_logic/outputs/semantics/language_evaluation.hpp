// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_LANGUAGE_EVALUATION_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SEMANTICS_LANGUAGE_EVALUATION_HPP_

#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/evaluation_policy.hpp"
#include "runir/kr/description_logic/semantics/evaluation_storage.hpp"
#include "runir/kr/description_logic/semantics/input_values.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/description_logic/outputs/declarations.hpp"
#include "runir/kr/description_logic/inputs/semantics/bind.hpp"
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

/// The inputs a DL feature reads, per category.
using InputBindings = boost::mp11::mp_apply<
    std::tuple,
    boost::mp11::mp_transform_q<boost::mp11::mp_bind<urd::Store, boost::mp11::mp_bind<urd::sequence, boost::mp11::mp_bind<runir::kr::description_logic::inputs::InputView, boost::mp11::_1>>>,
                                runir::kr::description_logic::CategoryTags>>;

/// A DL feature as a root: its constructor, and the inputs it reads.
struct Root
{
    runir::kr::description_logic::semantics::incremental::EvaluationRoot expression;
    InputBindings bindings;
};

/// The evaluation of DL features over states: the storages their denotations are built in (a source's, a target's,
/// and a call's argument caches) and the evaluation policy of the mode (Full: each state from scratch; Delta: the
/// roots' incremental graph).
template<typename Kind, typename Mode>
class Evaluation
{
    static_assert(tyr::TaskKind<Kind> && runir::kr::features::EvaluationModeTag<Mode>);

public:
    using TaskKind = Kind;
    using Root = runir::kr::description_logic::outputs::Root;

    /// The root a concrete DL feature evaluates through: its constructor, and the inputs it reads.
    template<OutputCategory Category>
    static Root root(urd::index_view<ConcreteFeature<Category>, runir::kr::features::Repository> feature)
    {
        auto root = Root { std::visit([](auto expression) -> runir::kr::description_logic::semantics::incremental::EvaluationRoot { return expression; }, feature.expression()), {} };
        runir::kr::description_logic::inputs::for_each_input(feature.expression(),
                                                             [&]<typename InputCategory>(runir::kr::description_logic::inputs::InputView<InputCategory> input)
                                                             {
                                                                 constexpr auto position = boost::mp11::mp_find<runir::kr::description_logic::CategoryTags, InputCategory>::value;
                                                                 std::get<position>(root.bindings).push_back(input);
                                                             });
        return root;
    }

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
    runir::kr::description_logic::inputs::ContextInputs<Kind> m_source_inputs;
    runir::kr::description_logic::inputs::ContextInputs<Kind> m_target_inputs;
    runir::kr::description_logic::inputs::ContextInputs<Kind> m_call_inputs;
    runir::kr::TaskContext<Kind>* m_task;
    /// Whether the source's (target's) latest context had its inputs filled: only then are the producers' changes
    /// relative to the inputs entered before.
    bool m_source_filled = false;
    bool m_target_filled = false;

    static urd::Store<urd::sequence<runir::kr::description_logic::semantics::incremental::EvaluationRoot>> expressions(std::span<const Root> roots)
    {
        auto result = urd::Store<urd::sequence<runir::kr::description_logic::semantics::incremental::EvaluationRoot>> {};
        for (const auto& root : roots)
            result.push_back(root.expression);
        return result;
    }

    /// Assigns the input changes of the transition into the current state from those the inputs' bound features
    /// reported (`inputs`); false where one knows no exact change.
    bool assign_input_changes(const runir::kr::description_logic::inputs::ContextInputs<Kind>& inputs,
                              runir::kr::description_logic::semantics::incremental::Delta& delta) const
    {
        auto exact = true;
        boost::mp11::mp_for_each<boost::mp11::mp_iota<boost::mp11::mp_size<runir::kr::description_logic::CategoryTags>>>(
            [&](auto position)
            {
                using Category = boost::mp11::mp_at_c<runir::kr::description_logic::CategoryTags, decltype(position)::value>;
                auto& added = delta.added.template input_changes<Category>();
                auto& removed = delta.removed.template input_changes<Category>();
                for (const auto& [identifier, change] : inputs.template changes<Category>())
                {
                    if (!exact)
                        return;
                    if (!change)
                    {
                        exact = false;
                        return;
                    }
                    runir::kr::features::for_each_element_change<Category>(*change,
                                                                           m_task->description_logic_denotation_repository->template get<tyr::formalism::Repository>(),
                                                                           [&](const auto& element, bool is_added)
                                                                           { (is_added ? added : removed).emplace_back(identifier, element); });
                }
            });
        return exact;
    }

    /// The input changes of a context, made after its inputs were bound (`inputs`); inexact unless the context before
    /// had its inputs bound too (`filled`, then set).
    auto input_changes(const runir::kr::description_logic::inputs::ContextInputs<Kind>& inputs, bool& filled) const
    {
        return [this, &inputs, before = std::exchange(filled, true)](runir::kr::description_logic::semantics::incremental::Delta& delta,
                                                                     const runir::kr::description_logic::semantics::InputValues& /*previous*/)
        { return before && assign_input_changes(inputs, delta); };
    }

public:
    Evaluation(runir::kr::TaskContext<Kind>& task_context, std::span<const Root> roots) :
        m_storage(*task_context.description_logic_denotation_repository),
        m_target_storage(*task_context.description_logic_denotation_repository),
        m_policy(*task_context.search_context->task, expressions(roots)),
        m_source_inputs(task_context),
        m_target_inputs(task_context),
        m_call_inputs(task_context),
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
        m_source_inputs.clear();
        m_call_caches.reset_dynamic();
        m_storage.reset_dynamic();
        m_policy.reset_source();
    }

    /// A new target state: its denotations and inputs are built again.
    void reset_target() noexcept
    {
        m_target_inputs.clear();
        m_target_storage.reset_dynamic();
        m_policy.reset_target();
    }

    /// Another call: its arguments' inputs are bound again.
    void reset_call() noexcept { m_call_inputs.clear(); }

    /// Another invocation (module, arguments, caller): the incremental evaluation starts again.
    void invalidate() noexcept { m_policy.invalidate(); }

    /// Contexts bind the inputs of `roots` (a module's) from now on.
    void select(std::span<const Root> roots)
    {
        boost::mp11::mp_for_each<boost::mp11::mp_iota<boost::mp11::mp_size<runir::kr::description_logic::CategoryTags>>>(
            [&](auto position)
            {
                auto& bindings = std::get<position>(m_bindings);
                bindings.clear();
                // An input that several roots read is bound once.
                for (const auto& root : roots)
                    for (const auto& input : std::get<position>(root.bindings))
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
    runir::kr::description_logic::inputs::ContextInputs<Kind>& source_inputs() noexcept { return m_source_inputs; }
    runir::kr::description_logic::inputs::ContextInputs<Kind>& target_inputs() noexcept { return m_target_inputs; }
    runir::kr::description_logic::inputs::ContextInputs<Kind>& call_inputs() noexcept { return m_call_inputs; }

    /// Over a planning state alone (no module's arguments or registers): the inputs are unbound.
    template<tyr::planning::StateBuilderViewConcept<Kind> S>
    auto make_source_context(runir::kr::TaskContext<Kind>& task_context, const S& state)
    {
        m_source_filled = false;
        return m_policy.make_source_context(runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), task_context.description_logic_builder, m_storage));
    }

    /// Over a planning state, with the inputs the selected roots read bound (source_inputs()): to features that read a
    /// module's arguments and registers.
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_source_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        auto& inputs = m_source_inputs.values();
        inputs.mark_complete();
        return m_policy.make_source_context(
            runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), task_context.description_logic_builder, m_storage, inputs),
            input_changes(m_source_inputs, m_source_filled));
    }

    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_target_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        auto& inputs = m_target_inputs.values();
        inputs.mark_complete();
        return m_policy.make_target_context(
            runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state), task_context.description_logic_builder, m_target_storage, inputs),
            input_changes(m_target_inputs, m_target_filled));
    }

    /// Call argument roots enter task storage directly; their intermediates use the ordinary source storage.
    template<tyr::planning::StateBuilderViewConcept<Kind> S, typename A, typename R>
    auto make_call_context(runir::kr::TaskContext<Kind>& task_context, S state, const A&, const R&)
    {
        auto& inputs = m_call_inputs.values();
        inputs.mark_complete();
        return runir::kr::description_logic::semantics::StateEvaluationContext<Kind>(urd::unpacked(state),
                                                                         task_context.description_logic_builder,
                                                                         m_call_caches,
                                                                         *task_context.description_logic_denotation_repository,
                                                                         m_storage,
                                                                         inputs);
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
