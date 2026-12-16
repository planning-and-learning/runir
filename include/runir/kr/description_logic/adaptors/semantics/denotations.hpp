// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SEMANTICS_DENOTATIONS_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SEMANTICS_DENOTATIONS_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/description_logic/semantics/denotation_view.hpp"
#include "runir/kr/features/declarations.hpp"
#include "runir/kr/features/semantics/values.hpp"
#include "runir/kr/task_context.hpp"

#include <concepts>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <variant>
#include <yggdrasil/formalism/canonicalization.hpp>

namespace runir::kr::description_logic::adaptors
{

/// The rows of a relation of Category's arity (a query's or a Datalog head's), interned as a DL denotation of Category.
/// Built through `builder`, interned in `repository`, over `num_objects` objects.
template<runir::kr::description_logic::ConceptOrRoleTag Category, typename Relation>
runir::kr::description_logic::semantics::DenotationView<Category> intern_rows(const Relation& relation,
                                                                              runir::kr::description_logic::semantics::Builder& builder,
                                                                              runir::kr::description_logic::semantics::DenotationRepository& repository,
                                                                              ygg::uint_t num_objects)
{
    constexpr auto arity = std::same_as<Category, runir::kr::description_logic::ConceptTag> ? std::size_t { 1 } : std::size_t { 2 };
    if (relation.arity() != arity)
        throw std::logic_error("intern_rows: the relation's arity is not its category's.");
    auto result = builder.template builder<runir::kr::description_logic::semantics::Denotation<Category>>(num_objects);
    for (const auto row : relation.rows())
        ygg::with_values(row,
                         [&](const auto& values)
                         {
                             const auto it = std::ranges::begin(values);
                             if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
                                 result->get().set(static_cast<ygg::uint_t>(it[0]));
                             else
                                 result->get(urd::index<tyr::formalism::Object>(static_cast<ygg::uint_t>(it[0]))).set(static_cast<ygg::uint_t>(it[1]));
                         });
    return repository.insert(*result, builder.records()).first;
}

/// The number of the task's objects.
template<tyr::TaskKind Kind>
ygg::uint_t num_objects(runir::kr::TaskContext<Kind>& task)
{ return static_cast<ygg::uint_t>(task.search_context->task->task().num_objects()); }

/// Calls `visit` with a set of object tuples as a DL denotation of Category: a DL denotation as it is, a relation's rows
/// interned (intern_rows). The parser admits only features of Category's arity there, so a DL denotation of the other
/// category is a logic error.
template<runir::kr::description_logic::ConceptOrRoleTag Category, tyr::TaskKind Kind, typename Visit>
decltype(auto) visit_denotation(const runir::kr::features::Value<runir::kr::features::RelationTag>& value, runir::kr::TaskContext<Kind>& task, Visit&& visit)
{
    using View = runir::kr::description_logic::semantics::DenotationView<Category>;
    using BuilderView = runir::kr::description_logic::semantics::DenotationBuilderView<Category>;
    using Result = std::invoke_result_t<Visit&, const View&>;
    return std::visit(
        [&](const auto& form) -> Result
        {
            using Form = std::remove_cvref_t<decltype(form)>;
            if constexpr (std::same_as<Form, View> || std::same_as<Form, BuilderView>)
                return visit(form);
            else if constexpr (runir::kr::features::RelationForm<Form>)
                return visit(intern_rows<Category>(form, task.description_logic_builder, *task.description_logic_denotation_repository, num_objects(task)));
            else
                throw std::logic_error("visit_denotation: a DL denotation of another category.");
        },
        value);
}

/// A feature's value as an interned DL denotation of Category (what a DL input reads): an interned denotation as it is,
/// one built in place interned, a relation's rows interned (intern_rows).
template<runir::kr::description_logic::CategoryTag Category>
runir::kr::description_logic::semantics::DenotationView<Category>
as_denotation(const runir::kr::features::Value<runir::kr::features::feature_category_t<Category>>& value,
              runir::kr::description_logic::semantics::Builder& builder,
              runir::kr::description_logic::semantics::DenotationRepository& repository,
              ygg::uint_t num_objects)
{
    using View = runir::kr::description_logic::semantics::DenotationView<Category>;
    using BuilderView = runir::kr::description_logic::semantics::DenotationBuilderView<Category>;
    using Denotation = runir::kr::description_logic::semantics::Denotation<Category>;
    return std::visit(
        [&](const auto& form) -> View
        {
            using Form = std::remove_cvref_t<decltype(form)>;
            if constexpr (std::same_as<Form, View>)
                return form;
            else if constexpr (std::same_as<Form, BuilderView>)
            {
                if constexpr (runir::kr::description_logic::ConceptOrRoleTag<Category>)
                {
                    auto result = builder.template builder<Denotation>(num_objects);
                    for (const auto element : form.views())
                    {
                        if constexpr (std::same_as<Category, runir::kr::description_logic::ConceptTag>)
                            result->get().set(static_cast<ygg::uint_t>(element.index().value));
                        else
                            result->get(element.first.index()).set(static_cast<ygg::uint_t>(element.second.index().value));
                    }
                    return repository.insert(*result, builder.records()).first;
                }
                else
                {
                    auto result = builder.template builder<Denotation>(form.value());
                    return repository.insert(*result, builder.records()).first;
                }
            }
            else if constexpr (runir::kr::features::RelationForm<Form>)
            {
                if constexpr (runir::kr::description_logic::ConceptOrRoleTag<Category>)
                    return intern_rows<Category>(form, builder, repository, num_objects);
                else
                    throw std::logic_error("as_denotation: a relation read as a Boolean or numerical value.");
            }
            else
                throw std::logic_error("as_denotation: a DL denotation of another category.");
        },
        value);
}

}  // namespace runir::kr::description_logic::adaptors

#endif
