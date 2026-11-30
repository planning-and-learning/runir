// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_SUCCESSORS_HPP_
#define RUNIR_DATASETS_SUCCESSORS_HPP_

#include "runir/datasets/task_class.hpp"

#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <tyr/formalism/declarations.hpp>
#include <tyr/formalism/planning/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/axioms/axiom_evaluator.hpp>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/environments/deterministic/environment.hpp>
#include <tyr/planning/environments/deterministic/nodes/labeled_node_view.hpp>
#include <tyr/planning/environments/deterministic/plans/plan_view.hpp>
#include <tyr/planning/environments/deterministic/plans/plans.hpp>
#include <tyr/planning/environments/successors/successors.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/states/state_builder.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <tyr/planning/successors/transition_label.hpp>
#include <urd/elements/child_view.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <vector>
#include <yggdrasil/formalism/row_data.hpp>

// What a task's search context gives of a node, composed from tyr's deterministic environment and its services
// (tyr/planning/environments/deterministic/environment.hpp): a node of a state, a successor registered or not, an
// applicable binding.

namespace runir::datasets
{

/// The deterministic environment over the context's services.
template<tyr::TaskKind Kind>
tyr::planning::Environment<tyr::planning::DeterministicTag, Kind> deterministic_environment(const TaskSearchContext<Kind>& search)
{ return tyr::planning::Environment<tyr::planning::DeterministicTag, Kind>(search.successor_generator, search.state_repository, search.axiom_evaluator); }

/// The action binding of a stored transition (an action applied or started), interned in the task's repository.
template<tyr::TaskKind Kind>
tyr::formalism::ActionRowView label_binding(const tyr::planning::TransitionView<Kind>& label)
{
    const auto binding = label.binding();
    if (!binding.has_value())
        throw std::invalid_argument("label_binding: the transition has no action binding (an end, or timed initial literals).");
    return urd::resolve(binding->index(), *label.context().task()->repository());
}

/// The transition that applies, or starts where it is durative, the interned action binding `binding`, stored in
/// `repository`.
template<tyr::TaskKind Kind>
urd::index<tyr::planning::Transition> binding_transition(tyr::planning::StateRepository<Kind>& repository, tyr::formalism::ActionRowView binding)
{
    auto transition = urd::data<tyr::planning::Transition> {};
    transition.kind = binding.relation().temporal_part().has_value() ? tyr::planning::TransitionKind::START : tyr::planning::TransitionKind::APPLY;
    transition.binding = binding.index();
    return repository.insert(transition).first.index();
}

/// A planning state as a search reaches it: a view of the state (S: registered and shared, or one being built and
/// borrowed), its metric and the accumulators its successors continue (total-cost, total-time). What the code over tyr's
/// states passes around; tyr's successor generator reads a node of its own records instead (node_of).
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S = tyr::planning::SharedStateBuilderView<Kind>>
class PlanningNode
{
public:
    PlanningNode(S state, ygg::float_t metric, tyr::planning::Accumulators accumulators) :
        m_state(std::move(state)),
        m_metric(metric),
        m_accumulators(accumulators)
    {
    }

    [[nodiscard]] const S& state() const noexcept { return m_state; }

    [[nodiscard]] ygg::float_t metric() const noexcept { return m_metric; }

    [[nodiscard]] const tyr::planning::Accumulators& accumulators() const noexcept { return m_accumulators; }

    /// Its record through its state's repository: of a node whose state is registered.
    [[nodiscard]] tyr::planning::OwnedNodeRecordView<Kind> pack() const
        requires std::same_as<S, tyr::planning::SharedStateBuilderView<Kind>>
    {
        return tyr::planning::OwnedNodeRecordView<Kind>(urd::data<tyr::planning::Node<Kind>>(m_state.pack().index(), m_metric, m_accumulators),
                                                        &m_state.context());
    }

    friend bool operator==(const PlanningNode& lhs, const PlanningNode& rhs)
    { return lhs.m_state == rhs.m_state && lhs.m_metric == rhs.m_metric && lhs.m_accumulators == rhs.m_accumulators; }

private:
    S m_state;
    ygg::float_t m_metric;
    tyr::planning::Accumulators m_accumulators;
};

/// A planning node and the action binding that led to it (Binding: interned, or borrowed from the successor generator
/// while it lends it).
template<tyr::TaskKind Kind,
         tyr::planning::StateBuilderViewConcept<Kind> S = tyr::planning::SharedStateBuilderView<Kind>,
         tyr::formalism::ActionRowViewConcept Binding = tyr::formalism::ActionRowView>
class LabeledPlanningNode
{
public:
    LabeledPlanningNode(Binding label, PlanningNode<Kind, S> node) : m_label(std::move(label)), m_node(std::move(node)) {}

    [[nodiscard]] const Binding& label() const noexcept { return m_label; }

    [[nodiscard]] const PlanningNode<Kind, S>& node() const noexcept { return m_node; }

    /// Its record through its state's repository, `repository`, which stores its node (inserted there: a record of its
    /// state's key and its metric): of an interned binding and a node whose state is registered there.
    [[nodiscard]] tyr::planning::OwnedLabeledNodeRecordView<Kind> pack(tyr::planning::StateRepository<Kind>& repository) const
        requires std::same_as<S, tyr::planning::SharedStateBuilderView<Kind>> && std::same_as<Binding, tyr::formalism::ActionRowView>
    {
        const auto& state = m_node.state();
        if (&state.context() != &repository)
            throw std::invalid_argument("LabeledPlanningNode::pack: its node is stored in the repository of its state.");
        auto node = urd::data<tyr::planning::Node<Kind>>(state.pack().index(), m_node.metric(), m_node.accumulators());
        const auto stored = repository.insert(node).first;
        return tyr::planning::OwnedLabeledNodeRecordView<Kind>(
            urd::data<tyr::planning::LabeledNode<Kind>>(binding_transition(repository, m_label), stored.index()),
            &repository);
    }

private:
    Binding m_label;
    PlanningNode<Kind, S> m_node;
};

/// A labeled node's record read back as a labeled planning node: its state unpacked from its repository and shared.
template<tyr::TaskKind Kind>
LabeledPlanningNode<Kind> unpacked(const tyr::planning::OwnedLabeledNodeRecordView<Kind>& packed)
{
    const auto node = packed.node();
    return LabeledPlanningNode<Kind>(label_binding<Kind>(packed.label()), PlanningNode<Kind>(node.state().unpack(), node.metric(), node.accumulators()));
}

/// A labeled node of tyr's records whose label is interned and whose node is built (as tyr's successor functions make
/// it), its state registered, as a labeled planning node: its state shared.
template<tyr::TaskKind Kind>
LabeledPlanningNode<Kind> labeled_planning_node(const std::type_identity_t<tyr::planning::LabeledNodeBuilderView<Kind>>& labeled)
{
    const auto node = urd::built_view(labeled.node());
    return LabeledPlanningNode<Kind>(label_binding<Kind>(urd::interned_view(labeled.label())),
                                     PlanningNode<Kind>(urd::built_view(node.state()).pack().unpack(), node.metric(), node.accumulators()));
}

/// A registered state, read through any view of it, shared: unpacked from its repository, so that it outlives the view
/// (a node's borrowed one, as Python hands it over).
template<tyr::TaskKind Kind>
tyr::planning::SharedStateBuilderView<Kind> shared_state(const std::type_identity_t<tyr::planning::StateBuilderView<Kind>>& state)
{
    const auto packed = state.pack();
    if (packed.index().is_none())
        throw std::invalid_argument("shared_state: the state is not registered in its repository.");
    return packed.unpack();
}

/// A node of `state` (a view of it: registered, or being built) with metric `metric` and accumulators `accumulators` (a
/// start: none): the state copied into a builder of its repository's pool, its index as it is. What tyr's successor
/// generator reads a source from.
// ponytail: one state copy per call. Hold the node across the calls on one state if a profile shows it.
template<tyr::TaskKind Kind>
tyr::planning::OwnedNodeBuilderView<Kind>
node_of(const std::type_identity_t<tyr::planning::StateBuilderView<Kind>>& state, ygg::float_t metric = 0, tyr::planning::Accumulators accumulators = {})
{
    auto builder = state.context().state_builder();
    builder->assign(state);
    return tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::NodeBuilder<Kind> { .index = {},
                                                                                        .state = std::move(builder),
                                                                                        .metric = metric,
                                                                                        .total_cost = accumulators.total_cost,
                                                                                        .total_time = accumulators.total_time },
                                                     &state.context());
}

/// The context's initial node as its record, read through the state repository: its state registered, its metric.
template<tyr::TaskKind Kind>
tyr::planning::OwnedNodeRecordView<Kind> packed_initial_node(const TaskSearchContext<Kind>& search)
{
    const auto initial = search.state_repository->initial_node(*search.axiom_evaluator);
    return tyr::planning::OwnedNodeRecordView<Kind>(initial.pack(), search.state_repository.get());
}

/// The plan of `actions` from `initial`, replayed in the context's state repository and stored there (urd's generic
/// intern: its nodes and labeled nodes first): the view of its index.
template<tyr::TaskKind Kind>
tyr::planning::PlanView<tyr::planning::DeterministicTag, Kind> replayed_plan(const TaskSearchContext<Kind>& search,
                                                                             const std::type_identity_t<tyr::planning::OwnedNodeRecordView<Kind>>& initial,
                                                                             std::span<const tyr::formalism::ActionRowView> actions)
{
    auto& repository = *search.state_repository;
    auto environment = deterministic_environment(search);
    auto plan = tyr::planning::replay_plan<Kind>(environment, urd::record(initial), actions);
    return repository.insert(plan, repository.builders()).first;
}

/// The successor of `node` by `binding`, registered in the context's state repository: generated, looked up, closed
/// under the axioms unless a state of its identity is registered already, registered. Its changes are written into the
/// generator's scratch delta, so a warm call allocates nothing for them.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
tyr::planning::NodeBuilder<Kind>
registered_successor(const TaskSearchContext<Kind>& search, const std::type_identity_t<tyr::planning::NodeBuilderView<Kind>>& node, Binding binding)
{
    auto& repository = *search.state_repository;
    auto& generator = *search.successor_generator;
    auto successor = tyr::planning::SuccessorBuilder<tyr::planning::DeterministicTag, Kind> {};
    std::swap(successor.delta, generator.scratch_delta());
    successor.state = repository.state_builder();
    successor.state_repository = &repository;
    successor.parent = node.state().unpack();
    if (!generator.generate_successor(node, binding, successor))
        throw std::invalid_argument("successor: the binding's transition cannot happen in the node's state.");
    repository.find(successor);
    search.axiom_evaluator->extend(successor);
    // Its state registered (as its changes to its parent), its label not: a node, which keeps no label.
    if (successor.state->index.is_none())
    {
        const auto hint = tyr::planning::SuccessorHint<Kind>::of(*successor.parent, successor.delta, repository);
        if (hint.has_value())
            repository.insert(*successor.state, repository.builders(), *hint);
        else
            repository.insert(*successor.state, repository.builders());
    }
    auto labeled = successor.labeled_node();
    std::swap(successor.delta, generator.scratch_delta());
    return urd::take(urd::built(labeled.node));
}

/// The successor of `node` by `binding`, closed under the axioms and registered nowhere, written into `out`: its state
/// builder is reused in place (its buffers kept), so a warm call allocates nothing.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
void write_unregistered_successor(const TaskSearchContext<Kind>& search,
                                  const std::type_identity_t<tyr::planning::NodeBuilderView<Kind>>& node,
                                  Binding binding,
                                  std::type_identity_t<tyr::planning::NodeBuilder<Kind>>& out)
{
    auto& generator = *search.successor_generator;
    auto successor = tyr::planning::SuccessorBuilder<tyr::planning::DeterministicTag, Kind> {};
    std::swap(successor.delta, generator.scratch_delta());
    urd::builder_of(out.state, [&search]() -> tyr::planning::StateBuilderHandle<Kind> { return search.state_repository->state_builder(); });
    successor.state = std::move(std::get<tyr::planning::StateBuilderHandle<Kind>>(out.state));
    // A state generated into is new: it has no index, whatever the builder held before.
    successor.state->set(urd::index<tyr::planning::State<Kind>> {});
    successor.state_repository = search.state_repository.get();
    successor.parent = node.state().unpack();
    if (!generator.generate_successor(node, binding, successor))
        throw std::invalid_argument("successor: the binding's transition cannot happen in the node's state.");
    search.axiom_evaluator->extend(successor);
    auto labeled = successor.labeled_node();
    out = urd::take(urd::built(labeled.node));
    std::swap(successor.delta, generator.scratch_delta());
}

/// The successor of `node` by `binding` as a planning node: registered in the context's state repository, its state
/// shared.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
PlanningNode<Kind>
registered_successor_node(const TaskSearchContext<Kind>& search, const std::type_identity_t<tyr::planning::NodeBuilderView<Kind>>& node, Binding binding)
{
    auto successor = registered_successor<Kind>(search, node, binding);
    const auto metric = successor.metric;
    const auto accumulators = tyr::planning::Accumulators { successor.total_cost, successor.total_time };
    return PlanningNode<Kind>(search.state_repository->share(std::move(std::get<tyr::planning::StateBuilderHandle<Kind>>(successor.state))),
                              metric,
                              accumulators);
}

/// The context's initial node as a planning node: its state registered and shared, its metric.
template<tyr::TaskKind Kind>
PlanningNode<Kind> initial_node(const TaskSearchContext<Kind>& search)
{
    const auto initial = search.state_repository->initial_node(*search.axiom_evaluator);
    return PlanningNode<Kind>(urd::built_view(initial.state()).pack().unpack(), initial.metric(), initial.accumulators());
}

/// The successor of a planning node by `binding`, registered in the context's state repository.
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S, tyr::formalism::ActionRowViewConcept Binding>
PlanningNode<Kind> successor_node(const TaskSearchContext<Kind>& search, const PlanningNode<Kind, S>& node, Binding binding)
{ return registered_successor_node<Kind>(search, node_of<Kind>(node.state(), node.metric(), node.accumulators()), binding); }

/// The successors of a planning node, registered in the context's state repository, each labeled by its binding,
/// interned.
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S>
std::vector<LabeledPlanningNode<Kind>> labeled_successor_nodes(const TaskSearchContext<Kind>& search, const PlanningNode<Kind, S>& node)
{
    auto result = std::vector<LabeledPlanningNode<Kind>> {};
    auto& repository = *search.state_repository;
    const auto source = node_of<Kind>(node.state(), node.metric(), node.accumulators());
    deterministic_environment(search).for_each_successor(
        source,
        [&](tyr::planning::SuccessorBuilder<tyr::planning::DeterministicTag, Kind>& successor)
        {
            repository.find(successor);
            search.axiom_evaluator->extend(successor);
            if (!search.successor_generator->applicable(successor))
                return;
            auto labeled = repository.insert(successor);
            auto& reached = urd::built(labeled.node);
            const auto metric = reached.metric;
            const auto accumulators = tyr::planning::Accumulators { reached.total_cost, reached.total_time };
            result.emplace_back(
                label_binding<Kind>(urd::resolve(std::get<urd::key_t<tyr::planning::Transition>>(labeled.label), std::as_const(repository))),
                PlanningNode<Kind>(repository.share(std::move(std::get<tyr::planning::StateBuilderHandle<Kind>>(reached.state))), metric, accumulators));
        });
    return result;
}

/// The successors of a planning node, registered in the context's state repository, without their labels.
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S>
std::vector<PlanningNode<Kind>> successor_nodes(const TaskSearchContext<Kind>& search, const PlanningNode<Kind, S>& node)
{
    auto result = std::vector<PlanningNode<Kind>> {};
    for (const auto& labeled : labeled_successor_nodes(search, node))
        result.push_back(labeled.node());
    return result;
}

/// `binding`, a row of the task's repository: an interned one as it is, a borrowed one (valid only while its giver
/// lends it) interned through `builder`. Of a binding the successor generator gave: it is not validated again.
template<tyr::TaskKind Kind>
tyr::formalism::ActionRowView
interned_binding(const tyr::planning::StateRepository<Kind>& repository, tyr::formalism::Builder& builder, tyr::planning::ActionBindingView<Kind> binding)
{
    if constexpr (std::same_as<Kind, tyr::GroundTag>)
    {
        return binding;
    }
    else
    {
        return repository.task()->repository()->insert(binding, builder).first;
    }
}

/// `binding`, which the context's successor generator gave, interned through the context's scratch: kept beyond the
/// time it is lent for.
template<tyr::TaskKind Kind>
tyr::formalism::ActionRowView interned_binding(TaskSearchContext<Kind>& search, std::type_identity_t<tyr::planning::ActionBindingView<Kind>> binding)
{ return interned_binding<Kind>(*search.state_repository, search.builder, binding); }

/// The action bindings applicable at a planning node, interned.
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S>
std::vector<tyr::formalism::ActionRowView> applicable_action_bindings(const TaskSearchContext<Kind>& search, const PlanningNode<Kind, S>& node)
{
    auto result = std::vector<tyr::formalism::ActionRowView> {};
    auto& generator = *search.successor_generator;
    generator.for_each_applicable_action_binding(
        node_of<Kind>(node.state(), node.metric(), node.accumulators()),
        {},
        [&](tyr::planning::ActionBindingView<Kind> binding)
        {
            result.push_back(label_binding<Kind>(
                urd::resolve(search.state_repository->insert(tyr::planning::TransitionLabel<Kind> { tyr::planning::TransitionKind::APPLY, binding, 0 }),
                             std::as_const(*search.state_repository))));
            return true;
        });
    return result;
}

/// The status of `binding` at `node` (check_action_binding) and, where it is applicable, the binding interned: through
/// the context's scratch, so that a warm call allocates nothing.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
tyr::planning::ActionBindingResult
applicable_action_binding(TaskSearchContext<Kind>& search, const std::type_identity_t<tyr::planning::NodeBuilderView<Kind>>& node, Binding binding)
{
    auto& generator = *search.successor_generator;
    const auto status = generator.check_action_binding(node, binding);
    if (status != tyr::planning::ActionBindingStatus::APPLICABLE)
    {
        return { status, std::nullopt };
    }
    else if constexpr (std::same_as<Binding, tyr::formalism::ActionRowView>)
    {
        return { status, binding };
    }
    else if constexpr (std::same_as<Kind, tyr::GroundTag>)
    {
        // An applicable ground binding names a ground action of the task: its row is interned already.
        return { status, search.task->repository()->find(binding, search.builder) };
    }
    else
    {
        return { status, interned_binding<Kind>(*search.state_repository, search.builder, binding) };
    }
}

}  // namespace runir::datasets

#endif
