// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_POLICY_SEMANTICS_EXECUTION_STORAGE_DETAIL_HPP_
#define RUNIR_KR_POLICY_SEMANTICS_EXECUTION_STORAGE_DETAIL_HPP_

#include "runir/kr/features/semantics/evaluation.hpp"
#include "runir/kr/features/semantics/relations.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/features/syntax/arity.hpp"
#include "runir/kr/policy/semantics/control_view.hpp"
#include "runir/kr/policy/semantics/execution_builder.hpp"
#include "runir/kr/policy/semantics/transition_evaluation_context.hpp"
#include "runir/kr/policy/syntax/module_view.hpp"
#include "runir/kr/policy/syntax/reset_pair_view.hpp"
#include "runir/kr/task_context.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <ranges>
#include <tyr/formalism/declarations.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/repr/values/dense_set.hpp>
#include <urd/store.hpp>
#include <variant>
#include <yggdrasil/formalism/canonicalization.hpp>
#include <yggdrasil/formalism/row_view.hpp>
#include <yggdrasil/formalism/values.hpp>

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

/// A row of values of these column types, all 0 (an unbound register's flag and objects), not interned.
template<tyr::TaskKind Kind, typename Types>
auto zero_row(runir::kr::TaskContext<Kind>& task, const Types& types)
{
    auto result = task.value_builder.relations().template checkout<runir::kr::features::ValueRow>();
    urd::copy_child(result->relation, runir::kr::features::value_schema(types, *task.value_repository, task.value_builder));
    result->values.clear();
    for (std::size_t column = 0; column < std::ranges::size(types); ++column)
        result->values.push_back(ygg::Value {});
    return result;
}

/// A row of values as written, interned in the task's value repository.
template<tyr::TaskKind Kind>
runir::kr::features::ValueRowView intern_row(runir::kr::TaskContext<Kind>& task, runir::kr::features::ValueRowBuilder& row)
{ return task.value_repository->insert(row, task.value_builder.relations()).first; }

/// A module's registers as it is entered: each unbound (its flag false), its objects following its flag.
template<tyr::TaskKind Kind>
auto empty_registers(runir::kr::TaskContext<Kind>& task, ModuleView module_)
{
    auto types = urd::Store<urd::sequence<ygg::TypeId>>();
    for (const auto register_ : module_.registers())
    {
        types.push_back(ygg::type_id<bool>);
        for (std::size_t i = 0; i < register_.arity(); ++i)
            types.push_back(ygg::type_id<ygg::uint_t>);
    }
    return zero_row(task, types);
}

/// The call arguments of the entry module: none.
template<tyr::TaskKind Kind>
auto no_arguments(runir::kr::TaskContext<Kind>& task)
{ return zero_row(task, urd::Store<urd::sequence<ygg::TypeId>>()); }

/// A module's histories as it is entered: for an indexical module an empty history (a relation of arity 1) per relation
/// feature (read only for those of arity 1), for any other none (docs/concept-policies.rst).
template<tyr::TaskKind Kind>
HistoriesView fresh_histories(runir::kr::TaskContext<Kind>& task, ModuleView module_)
{
    auto histories = task.control_builder.template checkout<Histories>();
    if (module_.indexical())
    {
        const auto empty = runir::kr::features::intern_relation(*task.value_repository, task.value_builder, 1, [](ygg::FreeScratchRelation&) {});
        // ponytail: features of another arity keep an unread empty history, so that a history's position is its feature's.
        for (std::size_t i = 0; i < module_.relation_features().size(); ++i)
            histories->concepts.push_back(empty);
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
    auto& repository = *task.value_repository;
    const auto features = module_.relation_features();
    const auto before_histories = previous.concepts();
    auto histories = task.control_builder.template checkout<Histories>();
    for (const auto history : before_histories)
        histories->concepts.push_back(history);
    auto changed = urd::Store<urd::set<std::size_t>, urd::dense> {};
    auto entered = urd::Store<urd::sequence<ygg::Value>> {};
    bool progress = !binding.has_value();
    for (std::size_t i = 0; i < features.size(); ++i)
    {
        const auto feature = features[static_cast<std::ptrdiff_t>(i)];
        if (runir::kr::features::arity(feature) != 1)
            continue;
        const auto before = evaluate<Kind>(feature, transition.source_context());
        const auto after = evaluate<Kind>(feature, transition.target_context());
        const auto history = runir::kr::features::relation_value(repository, before_histories[i]);
        // The feature's new objects are admitted when none was in its history before.
        auto admitted = true;
        entered.clear();
        runir::kr::features::for_each_tuple(after,
                                            [&](const auto& values)
                                            {
                                                if (!runir::kr::features::contains_tuple(before, values))
                                                {
                                                    admitted = admitted && !history.contains(values);
                                                    entered.push_back(std::ranges::begin(values)[0]);
                                                }
                                                return true;
                                            });
        if (!admitted)
            return std::nullopt;
        if (!entered.empty()
            || !runir::kr::features::for_each_tuple(before, [&](const auto& values) { return runir::kr::features::contains_tuple(after, values); }))
            changed.insert(i);
        if (entered.empty())
            continue;
        if (!progress)
            for (std::size_t j = 0; j < original_arity(binding->relation()) && !progress; ++j)
                progress = std::ranges::find(entered, static_cast<ygg::Value>(binding->value(j))) != entered.end();  // object columns: the objects' indices
        histories->concepts[i] = runir::kr::features::intern_relation(repository,
                                                                      task.value_builder,
                                                                      1,
                                                                      [&](ygg::FreeScratchRelation& rows)
                                                                      {
                                                                          for (const auto row : history.rows())
                                                                              ygg::with_values(row, [&](const auto& values) { rows.insert(values); });
                                                                          for (const auto object : entered)
                                                                              rows.insert(std::array { object });
                                                                      });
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
                        histories->concepts[before] = runir::kr::features::intern_relation(repository, task.value_builder, 1, [](ygg::FreeScratchRelation&) {});
    return task.control_repository->insert(*histories, task.control_builder).first;
}

}  // namespace runir::kr::policy::detail

#endif
