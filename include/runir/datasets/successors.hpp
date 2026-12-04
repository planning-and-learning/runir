// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_DATASETS_SUCCESSORS_HPP_
#define RUNIR_DATASETS_SUCCESSORS_HPP_

#include "runir/datasets/task_class.hpp"
#include "tyr/formalism/planning/environment_actions.hpp"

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
#include <tyr/planning/environments/deterministic/successors/successor_builder.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/environments/deterministic/plans/plan_builder.hpp>
#include <tyr/planning/environments/deterministic/plans/plan_view.hpp>
#include <tyr/planning/environments/deterministic/plans/plans.hpp>
#include <tyr/planning/environments/successors/successors.hpp>
#include <tyr/planning/nodes/node_builder.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/states/state_builder.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/successor_generator.hpp>
#include <tyr/planning/successors/transition_builder.hpp>
#include <tyr/planning/successors/transition_view.hpp>
#include <urd/elements/child.hpp>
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
tyr::planning::Environment<tyr::DeterministicTag, Kind> deterministic_environment(const TaskSearchContext<Kind>& search)
{ return tyr::planning::Environment<tyr::DeterministicTag, Kind>(search.successor_generator, search.state_repository, search.axiom_evaluator); }

/// The action binding of a transition (any reading of one: a label, or a successor's label as its view reads it; an
/// action applied or started), interned in the task's repository, which the label's state repository nests.
template<typename Reading>
tyr::formalism::ActionRowView label_binding(const Reading& label)
{
    const auto& repository = label.context();
    return tyr::planning::visit_transition(
        label,
        [&]<typename V>(const V& transition) -> tyr::formalism::ActionRowView
        {
            if constexpr (std::same_as<typename urd::view_kind<V>::type, tyr::planning::ActionTransition>)
            {
                return urd::visit_view(transition.binding(),
                                       [&]<typename R>(const R& row) -> tyr::formalism::ActionRowView
                                       {
                                           if constexpr (urd::Indexed<R>)
                                               return urd::resolve(row.index(), *repository.task()->repository());
                                           else
                                           {
                                               auto builder = tyr::formalism::Builder {};
                                               return repository.task()->repository()->insert(row, builder).first;
                                           }
                                       });
            }
            else
            {
                throw std::invalid_argument("label_binding: the transition has no action binding (an end, timed initial literals, or the initial one).");
            }
        });
}

/// The result of checking an action binding at a node: its status and, where it is applicable, the binding interned.
struct ActionBindingResult
{
    tyr::planning::ActionBindingStatus status = tyr::planning::ActionBindingStatus::INAPPLICABLE;
    std::optional<tyr::formalism::ActionRowView> binding;
};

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
    [[nodiscard]] tyr::planning::OwnedNodeBuilderView<Kind> pack() const
        requires std::same_as<S, tyr::planning::SharedStateBuilderView<Kind>>
    {
        return tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::keyed_node<Kind>(m_state.pack().index(), m_metric, m_accumulators),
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

    /// The deterministic successor it is, read through its state's repository, `repository`: its label the transition of
    /// its interned binding, its node its state's key (registered there) and its metric.
    [[nodiscard]] tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind> pack(tyr::planning::StateRepository<Kind>& repository) const
        requires std::same_as<S, tyr::planning::SharedStateBuilderView<Kind>> && std::same_as<Binding, tyr::formalism::ActionRowView>
    {
        const auto& state = m_node.state();
        if (&state.context() != &repository)
            throw std::invalid_argument("LabeledPlanningNode::pack: its node is read through the repository of its state.");
        auto successor = tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind> {};
        tyr::planning::build_action_transition(urd::builder_of(successor.label, repository.builders()), repository.builders(), m_label);
        urd::builder_of(successor.node, repository.builders()) = tyr::planning::keyed_node<Kind>(state.pack().index(), m_node.metric(), m_node.accumulators());
        return tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>(std::move(successor), &repository);
    }

private:
    Binding m_label;
    PlanningNode<Kind, S> m_node;
};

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

/// A deterministic successor whose node's state is registered (as tyr's environment makes it, or pack), as a labeled
/// planning node: its binding interned, its state shared.
template<tyr::TaskKind Kind, typename V>
LabeledPlanningNode<Kind> labeled_planning_node(const V& successor)
{
    const auto node = urd::built_view(successor.node());
    return LabeledPlanningNode<Kind>(label_binding(successor.label()),
                                     PlanningNode<Kind>(shared_state<Kind>(node.state().unpack()), node.metric(), node.accumulators()));
}

/// A packed labeled node read back as a labeled planning node.
template<tyr::TaskKind Kind>
LabeledPlanningNode<Kind> unpacked(const tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind>& packed)
{ return labeled_planning_node<Kind>(packed); }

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
    return tyr::planning::OwnedNodeBuilderView<Kind>(tyr::planning::NodeBuilder<Kind> { .state = std::move(builder),
                                                                                        .metric = metric,
                                                                                        .total_cost = accumulators.total_cost,
                                                                                        .total_time = accumulators.total_time },
                                                     &state.context());
}

/// The context's initial node, read through the state repository: its state registered, its metric.
template<tyr::TaskKind Kind>
tyr::planning::OwnedNodeBuilderView<Kind> packed_initial_node(const TaskSearchContext<Kind>& search)
{ return search.state_repository->initial_node(*search.axiom_evaluator); }

/// The plan of `actions` from `initial`, replayed in the context's state repository, each successor registered.
template<tyr::TaskKind Kind>
tyr::planning::OwnedPlanBuilderView<tyr::DeterministicTag, Kind> replayed_plan(const TaskSearchContext<Kind>& search,
                                                                               const std::type_identity_t<tyr::planning::NodeBuilderView<Kind>>& initial,
                                                                               std::span<const tyr::formalism::ActionRowView> actions)
{
    auto environment = deterministic_environment(search);
    return tyr::planning::OwnedPlanBuilderView<tyr::DeterministicTag, Kind>(tyr::planning::replay_plan<Kind>(environment, initial, actions),
                                                                            search.state_repository.get());
}

/// The applicable actions of `node` for the action of `binding` alone.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
tyr::planning::ApplicableActions<Kind>
actions_for(const TaskSearchContext<Kind>& search, const std::type_identity_t<tyr::planning::NodeBuilderView<Kind>>& node, Binding binding)
{
    return search.successor_generator->applicable_actions(
        node,
        tyr::planning::ActionBindingFilter<Kind> { .action = tyr::planning::action_of(binding), .accept = {}, .stop = {} });
}

/// The successor by `binding` of the node of `actions` (its applicable actions, evaluated for `binding`'s action or
/// all: an enumeration's, inside which it is generated), registered in the context's state repository: generated,
/// looked up, closed under the axioms unless a state of its identity is registered already, registered.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
tyr::planning::NodeBuilder<Kind>
registered_successor(const TaskSearchContext<Kind>& search, const std::type_identity_t<tyr::planning::ApplicableActions<Kind>>& actions, Binding binding)
{
    auto& repository = *search.state_repository;
    auto successor = tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind> {};
    auto state = repository.state_builder();
    state->parent = actions.node().state().unpack();
    urd::builder_of(successor.node, repository.builders()).state = std::move(state);
    if (!search.successor_generator->generate_successor(actions, binding, repository, successor))
        throw std::invalid_argument("successor: the binding's transition cannot happen in the node's state.");
    repository.find(successor);
    search.axiom_evaluator->extend(successor, repository);
    // Its state registered (as its changes to its parent), its label not: a node, which keeps no label.
    if (auto& registered = tyr::planning::state_of(successor); registered.index.is_none())
        repository.insert(registered);
    return std::exchange(urd::built(successor.node), {});
}

/// The successor by `binding` of the node of `actions`, closed under the axioms and registered nowhere, written into
/// `out`: its state builder is reused in place (its buffers kept), so a warm call allocates nothing.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
void write_unregistered_successor(const TaskSearchContext<Kind>& search,
                                  const std::type_identity_t<tyr::planning::ApplicableActions<Kind>>& actions,
                                  Binding binding,
                                  std::type_identity_t<tyr::planning::NodeBuilder<Kind>>& out)
{
    auto& repository = *search.state_repository;
    auto successor = tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind> {};
    urd::builder_of(out.state, [&repository]() -> tyr::planning::StateBuilderHandle<Kind> { return repository.state_builder(); });
    auto& reached = urd::builder_of(successor.node, repository.builders());
    reached.state = std::move(std::get<tyr::planning::StateBuilderHandle<Kind>>(out.state));
    // A state generated into is new: it has no index, whatever the builder held before.
    urd::built(reached.state).set(urd::index<tyr::planning::State<Kind>> {});
    if (!search.successor_generator->generate_successor(actions, binding, repository, successor))
        throw std::invalid_argument("successor: the binding's transition cannot happen in the node's state.");
    search.axiom_evaluator->extend(successor, repository);
    out = std::exchange(urd::built(successor.node), {});
}

/// The successor by `binding` of the node of `actions` as a planning node: registered in the context's state
/// repository, its state shared.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
PlanningNode<Kind>
registered_successor_node(const TaskSearchContext<Kind>& search, const std::type_identity_t<tyr::planning::ApplicableActions<Kind>>& actions, Binding binding)
{
    auto successor = registered_successor<Kind>(search, actions, binding);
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
    return PlanningNode<Kind>(shared_state<Kind>(initial.state().unpack()), initial.metric(), initial.accumulators());
}

/// The successor of a planning node by `binding`, registered in the context's state repository.
template<tyr::TaskKind Kind, tyr::planning::StateBuilderViewConcept<Kind> S, tyr::formalism::ActionRowViewConcept Binding>
PlanningNode<Kind> successor_node(const TaskSearchContext<Kind>& search, const PlanningNode<Kind, S>& node, Binding binding)
{
    const auto source = node_of<Kind>(node.state(), node.metric(), node.accumulators());
    return registered_successor_node<Kind>(search, actions_for<Kind>(search, source, binding), binding);
}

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
        [&](tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind>& successor)
        {
            repository.find(successor);
            search.axiom_evaluator->extend(successor, repository);
            if (!search.successor_generator->applicable(successor, repository))
                return;
            auto labeled = repository.insert(successor);
            auto& reached = urd::built(labeled.node);
            const auto metric = reached.metric;
            const auto accumulators = tyr::planning::Accumulators { reached.total_cost, reached.total_time };
            result.emplace_back(
                label_binding(urd::resolve(urd::built(labeled.label), std::as_const(repository))),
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
    auto builder = tyr::formalism::Builder {};
    generator.for_each_applicable_action_binding(generator.applicable_actions(node_of<Kind>(node.state(), node.metric(), node.accumulators())),
                                                 [&](tyr::planning::ActionBindingView<Kind> binding)
                                                 {
                                                     result.push_back(interned_binding<Kind>(*search.state_repository, builder, binding));
                                                     return true;
                                                 });
    return result;
}

/// The status of `binding` at `node` (check_action_binding) and, where it is applicable, the binding interned: through
/// the context's scratch, so that a warm call allocates nothing.
template<tyr::TaskKind Kind, tyr::formalism::ActionRowViewConcept Binding>
ActionBindingResult
applicable_action_binding(TaskSearchContext<Kind>& search, const std::type_identity_t<tyr::planning::NodeBuilderView<Kind>>& node, Binding binding)
{
    auto& generator = *search.successor_generator;
    const auto status = generator.check_action_binding(actions_for<Kind>(search, node, binding), binding);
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
