// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_LABELED_NODE_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_LABELED_NODE_HPP_

#include <concepts>
#include <stdexcept>
#include <tyr/formalism/planning/declarations.hpp>
#include <tyr/formalism/repository.hpp>
#include <tyr/planning/declarations.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_builder.hpp>
#include <tyr/planning/environments/deterministic/successors/successor_view.hpp>
#include <tyr/planning/nodes/node_builder.hpp>
#include <tyr/planning/nodes/node_view.hpp>
#include <tyr/planning/states/state_repository.hpp>
#include <tyr/planning/successors/transition_builder.hpp>
#include <tyr/planning/successors/transition_view.hpp>
#include <urd/elements/child.hpp>
#include <urd/elements/view.hpp>
#include <utility>

namespace runir::kr::policy
{
/// A candidate successor as rule evaluation reads it: tyr's node it reaches (Node: registered and owned, or borrowed
/// from the scratch it was generated into) and the action binding of its transition (Binding: interned, or borrowed from
/// the successor generator while it lends it). tyr's successor holds its label as a transition built into a builder, so
/// it cannot borrow a binding.
template<tyr::TaskKind Kind,
         typename Node = tyr::planning::OwnedNodeBuilderView<Kind>,
         tyr::formalism::ActionRowViewConcept Binding = tyr::formalism::ActionRowView>
class LabeledNode
{
public:
    LabeledNode(Binding label, Node node) : m_label(std::move(label)), m_node(std::move(node)) {}

    /// tyr's deterministic successor `successor` (any reading of one: its label interned or built, its node's state
    /// registered or built), as pack() makes one: its transition's binding interned (through `builder` where it is
    /// built), its node's state copied into a builder (tyr::planning::node).
    template<typename Successor>
        requires std::same_as<Node, tyr::planning::OwnedNodeBuilderView<Kind>> && std::same_as<Binding, tyr::formalism::ActionRowView>
    LabeledNode(const Successor& successor, tyr::formalism::Builder& builder) :
        // NOLINTNEXTLINE(bugprone-unchecked-optional-access): value() is the check: it throws for a label without a binding
        m_label(successor.context().task()->repository()->insert(successor.label().binding().value(), builder).first),
        m_node(tyr::planning::node<Kind>(successor.node().state().unpack(), successor.node().metric(), successor.node().accumulators()), &successor.context())
    {
    }

    [[nodiscard]] const Binding& label() const noexcept { return m_label; }

    [[nodiscard]] const Node& node() const noexcept { return m_node; }

    /// tyr's deterministic successor it is, kept beyond its node (registered or borrowed), read through `repository`:
    /// its label the transition of its binding, its node's state copied into a builder (tyr::planning::node).
    [[nodiscard]] tyr::planning::OwnedSuccessorBuilderView<tyr::DeterministicTag, Kind> pack(tyr::planning::StateRepository<Kind>& repository) const
    {
        auto successor = tyr::planning::SuccessorBuilder<tyr::DeterministicTag, Kind> {};
        tyr::planning::build_action_transition(urd::builder_of(successor.label, repository.builders()), repository.builders(), m_label);
        urd::builder_of(successor.node, repository.builders()) = tyr::planning::node<Kind>(m_node.state().unpack(), m_node.metric(), m_node.accumulators());
        return urd::resolve(std::move(successor), repository);
    }

private:
    Binding m_label;
    Node m_node;
};
}  // namespace runir::kr::policy

#endif
