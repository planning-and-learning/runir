// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SEMANTICS_BIND_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_INPUTS_SEMANTICS_BIND_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/inputs/semantics/denotations.hpp"
#include "runir/kr/description_logic/inputs/syntax/input_view.hpp"
#include "runir/kr/description_logic/semantics/evaluation_detail.hpp"
#include "runir/kr/description_logic/semantics/incremental/evaluation_decl.hpp"
#include "runir/kr/description_logic/semantics/input_values.hpp"
#include "runir/kr/description_logic/semantics/state_evaluation_context.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/changes.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/task_context.hpp"

#include <boost/mp11.hpp>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace runir::kr::description_logic::inputs
{

/// The inputs a kind of DL context (a source's, a target's, a call's) reads, bound before it is made: each its bound
/// feature's value as a DL denotation and, for Delta mode, the change that feature reported.
template<tyr::TaskKind Kind>
class ContextInputs
{
    template<CategoryTag Category>
    using Changes = urd::Store<urd::sequence<
        std::pair<InputIdentifier<Category>, std::optional<runir::kr::features::Change<runir::kr::features::feature_category_t<Category>>>>>>;

    runir::kr::description_logic::semantics::InputValues m_values;
    std::tuple<Changes<ConceptTag>, Changes<RoleTag>> m_changes;
    runir::kr::TaskContext<Kind>* m_task;

public:
    explicit ContextInputs(runir::kr::TaskContext<Kind>& task) : m_task(&task) {}

    [[nodiscard]] runir::kr::description_logic::semantics::InputValues& values() noexcept { return m_values; }
    [[nodiscard]] const runir::kr::description_logic::semantics::InputValues& values() const noexcept { return m_values; }
    [[nodiscard]] runir::kr::TaskContext<Kind>& task() const noexcept { return *m_task; }

    /// The changes the bound features of the inputs of Category reported, in the order they were bound.
    template<CategoryTag Category>
    [[nodiscard]] const Changes<Category>& changes() const noexcept
    { return std::get<boost::mp11::mp_find<CategoryTags, Category>::value>(m_changes); }

    template<CategoryTag Category>
    void record(InputIdentifier<Category> identifier, std::optional<runir::kr::features::Change<runir::kr::features::feature_category_t<Category>>> change)
    { std::get<boost::mp11::mp_find<CategoryTags, Category>::value>(m_changes).emplace_back(identifier, std::move(change)); }

    /// Another state: no input is bound.
    void clear() noexcept
    {
        m_values.clear();
        std::apply([](auto&... changes) { (changes.clear(), ...); }, m_changes);
    }
};

/// Whether an input is bound for the kind of context made next.
template<tyr::TaskKind Kind, CategoryTag Category, typename C>
bool bound(urd::index_view<Input<Category>, C> input, const ContextInputs<Kind>& inputs)
{ return inputs.values().contains(input.identifier()); }

/// Binds an input for the kind of context made next: its bound feature's value as a DL denotation, and its change.
template<tyr::TaskKind Kind, CategoryTag Category, typename C>
void bind_input(urd::index_view<Input<Category>, C> input,
          const runir::kr::features::Value<runir::kr::features::feature_category_t<Category>>& value,
          std::optional<runir::kr::features::Change<runir::kr::features::feature_category_t<Category>>> change,
          ContextInputs<Kind>& inputs)
{
    auto& task = inputs.task();
    inputs.values().assign(input.identifier(),
                           as_denotation<Category>(value,
                                                   task.description_logic_builder,
                                                   *task.description_logic_denotation_repository,
                                                   static_cast<ygg::uint_t>(task.search_context->task->task().num_objects())));
    inputs.record(input.identifier(), std::move(change));
}

/// Whether an input is bound in a full context, which binds what features read as they read them.
template<tyr::TaskKind Kind, CategoryTag Category, typename C>
bool bound(urd::index_view<Input<Category>, C> input, const runir::kr::description_logic::semantics::StateEvaluationContext<Kind>& context)
{ return context.inputs().contains(input.identifier()); }

/// Binds an input in a full context: its bound feature's value as a DL denotation.
template<tyr::TaskKind Kind, CategoryTag Category, typename C>
void bind_input(urd::index_view<Input<Category>, C> input,
          const runir::kr::features::Value<runir::kr::features::feature_category_t<Category>>& value,
          const std::optional<runir::kr::features::Change<runir::kr::features::feature_category_t<Category>>>& /*change*/,
          runir::kr::description_logic::semantics::StateEvaluationContext<Kind>& context)
{
    context.inputs().assign(
        input.identifier(),
        as_denotation<Category>(value, context.builder(), context.denotation_repository(), runir::kr::description_logic::semantics::detail::num_objects<Kind>(context)));
}

/// A delta context's inputs are bound when it is made (ContextInputs).
template<tyr::TaskKind Kind, typename Context, CategoryTag Category, typename C>
bool bound(urd::index_view<Input<Category>, C> /*input*/, const runir::kr::description_logic::semantics::incremental::StateEvaluation<Kind, Context>& /*context*/) noexcept
{ return true; }

template<tyr::TaskKind Kind, typename Context, CategoryTag Category, typename C>
void bind_input(urd::index_view<Input<Category>, C> /*input*/,
          const runir::kr::features::Value<runir::kr::features::feature_category_t<Category>>& /*value*/,
          const std::optional<runir::kr::features::Change<runir::kr::features::feature_category_t<Category>>>& /*change*/,
          runir::kr::description_logic::semantics::incremental::StateEvaluation<Kind, Context>& /*context*/)
{ throw std::logic_error("DL evaluation: a delta context's inputs are bound when it is made."); }

}  // namespace runir::kr::description_logic::inputs

#endif
