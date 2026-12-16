// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_STORAGE_DETAIL_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_STORAGE_DETAIL_HPP_

#include "runir/kr/description_logic/semantics/interning.hpp"
#include "runir/kr/policy/semantics/control_view.hpp"
#include "runir/kr/policy/semantics/execution_builder.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/reset_pair_view.hpp"
#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/features/semantics/relations.hpp"
#include "runir/kr/description_logic/semantics/register_values_data.hpp"
#include "runir/kr/description_logic/adaptors/semantics/denotations.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "runir/kr/policy/semantics/transition_evaluation_context.hpp"
#include "runir/kr/task_context.hpp"

#include <cstddef>
#include <optional>
#include <tyr/formalism/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/dense_set.hpp>
#include <urd/store.hpp>
#include <variant>
#include <yggdrasil/formalism/row_view.hpp>

namespace runir::kr::policy::detail
{

/// The original arity of an action variant, in whichever form a binding holds it (a stored action or one built).
template<typename Relation>
std::size_t original_arity(const Relation& relation)
{
    return urd::visit_view(
        relation,
        [](const auto& variant)
        {
            return std::visit([](const auto& action)
                              { return tyr::formalism::visit_instantaneous(action, [](const auto& instantaneous) { return instantaneous.original_arity(); }); },
                              variant.variant());
        });
}

/// A module's registers as it is entered: each unbound, an empty relation of its arity.
template<tyr::TaskKind Kind>
auto empty_registers(runir::kr::TaskContext<Kind>& task, ModuleView module_)
{
    auto result = task.description_logic_builder.template scratch<runir::kr::description_logic::semantics::RegisterValues>();
    for (const auto register_ : module_.registers())
        result->values.push_back(
            runir::kr::features::empty_relation_value(*task.description_logic_denotation_repository, task.description_logic_builder, register_.arity()));
    return result;
}

/// A module's histories as it is entered: for an indexical module an empty history per relation feature (read only for
/// those of arity 1), for any other none (docs/concept-policies.rst).
template<tyr::TaskKind Kind>
HistoriesView fresh_histories(runir::kr::TaskContext<Kind>& task, ModuleView module_)
{
    using Denotation = runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::ConceptTag>;
    auto histories = task.control_builder.template checkout<Histories>();
    if (module_.indexical())
    {
        const auto num_objects = static_cast<ygg::uint_t>(task.search_context->task->task().num_objects());
        auto empty = task.description_logic_builder.template builder<Denotation>(num_objects);
        const auto stored = task.description_logic_denotation_repository->insert(*empty, task.description_logic_builder.records()).first;
        // ponytail: features of another arity keep an unread empty history, so that a history's position is its feature's.
        for (std::size_t i = 0; i < module_.relation_features().size(); ++i)
            histories->concepts.emplace_back() = stored.index();
    }
    return task.control_repository->insert(*histories, task.control_builder).first;
}

/// The histories after a transition within a module (docs/concept-policies.rst). A module that is not indexical keeps its
/// (empty) histories. In an indexical one the transition is not admitted (none) when an object entering a relation feature of arity 1
/// is in that feature's history already; otherwise each history gains its feature's entering objects, then each feature
/// that changed clears the histories its reset pairs put before it. With a binding (a concept rule's), some object of
/// its action's arguments must enter a relation feature of arity 1.
template<tyr::TaskKind Kind,
         runir::kr::policy::TransitionEvaluationContextConcept<Kind> Transition,
         ygg::RowViewConcept<tyr::formalism::ActionVariant<tyr::LiftedTag>> Binding>
std::optional<HistoriesView>
next_histories(runir::kr::TaskContext<Kind>& task, ModuleView module_, HistoriesView previous, Transition& transition, const std::optional<Binding>& binding)
{
    if (!module_.indexical())
        return previous;
    using Denotation = runir::kr::description_logic::semantics::Denotation<runir::kr::description_logic::ConceptTag>;
    const auto features = module_.relation_features();
    const auto before_histories = previous.concepts();
    auto histories = task.control_builder.template checkout<Histories>();
    for (const auto history : before_histories)
        histories->concepts.emplace_back() = history.index();
    auto changed = urd::Store<urd::set<std::size_t>, urd::dense> {};
    bool progress = !binding.has_value();
    for (std::size_t i = 0; i < features.size(); ++i)
    {
        const auto feature = features[static_cast<std::ptrdiff_t>(i)];
        if (runir::kr::features::arity(feature) != 1)
            continue;
        // Whether the feature's new objects are admitted (none was in its history before).
        const auto admitted = runir::kr::description_logic::adaptors::visit_denotation<runir::kr::description_logic::ConceptTag>(
            evaluate<Kind>(feature, transition.source_context()),
            task,
            [&](const auto& before)
            {
                return runir::kr::description_logic::adaptors::visit_denotation<runir::kr::description_logic::ConceptTag>(
                    evaluate<Kind>(feature, transition.target_context()),
                    task,
                    [&](const auto& after) -> bool
            {
                auto entered = task.description_logic_builder.template builder<Denotation>(before.num_objects());
                entered->get().copy_from(after.value());
                entered->get() -= before.value();
                if (entered->get().intersects(before_histories[i].value()))
                    return false;
                if (before.value() != after.value())
                    changed.insert(i);
                if (!entered->get().any())
                    return true;
                if (!progress)
                    for (std::size_t j = 0; j < original_arity(binding->relation()) && !progress; ++j)
                        progress = entered->get().test(static_cast<ygg::uint_t>(binding->value(j)));  // object columns: the objects' indices
                entered->get() |= before_histories[i].value();
                histories->concepts[i] = task.description_logic_denotation_repository->insert(*entered, task.description_logic_builder.records()).first;
                return true;
                    });
            });
        if (!admitted)
            return std::nullopt;
    }
    if (!progress)
        return std::nullopt;
    // Resets come after admission and accumulation, so they clear what entered in this step too.
    // ponytail: scans the pairs per feature; index them by `after` if modules get many reset pairs.
    for (const auto pair : module_.reset_pairs())
        for (std::size_t after = 0; after < features.size(); ++after)
            if (changed.contains(after) && pair.after().index() == features[static_cast<std::ptrdiff_t>(after)].index())
                for (std::size_t before = 0; before < features.size(); ++before)
                    if (pair.before().index() == features[static_cast<std::ptrdiff_t>(before)].index())
                    {
                        auto empty = task.description_logic_builder.template builder<Denotation>(
                            static_cast<ygg::uint_t>(task.search_context->task->task().num_objects()));
                        histories->concepts[before] = task.description_logic_denotation_repository->insert(*empty, task.description_logic_builder.records()).first;
                    }
    return task.control_repository->insert(*histories, task.control_builder).first;
}

}  // namespace runir::kr::policy::detail

#endif
