// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_RELATIONS_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_RELATIONS_HPP_

#include "runir/kr/description_logic/semantics/builder.hpp"
#include "runir/kr/description_logic/semantics/denotation_repository.hpp"
#include "runir/kr/features/semantics/values.hpp"

#include <cstddef>
#include <ranges>
#include <span>
#include <urd/elements/copy.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/formalism/column_layout.hpp>
#include <yggdrasil/formalism/copy.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/scratch_relation.hpp>

namespace runir::kr::features
{

/// The column layout of a relation of object tuples of `arity`.
inline urd::Store<urd::sequence<ygg::ColumnLayout>> relation_columns(std::size_t arity)
{
    auto columns = urd::Store<urd::sequence<ygg::ColumnLayout>>();
    for (std::size_t i = 0; i < arity; ++i)
        columns.push_back(ygg::ColumnLayout { urd::index<ygg::Column>(ygg::to_uint_t(i)), ygg::type_id<ygg::uint_t> });
    return columns;
}

/// The rows `fill` writes into a scratch relation of `arity` columns (drawn from `scratch`), interned as a free relation
/// of `repository` from scratch records of `storage`: how registers and relation call arguments are kept.
template<typename Fill>
ygg::FreeRelationView intern_relation(std::size_t arity,
                                      Fill&& fill,
                                      ygg::FreeScratchRelations& scratch,
                                      ygg::FreeRelationRepository& repository,
                                      ygg::FreeRelationStorage& storage)
{
    auto rows = scratch.draw(relation_columns(arity));
    fill(*rows);
    return repository.view(urd::copy(rows->view(), repository, storage));
}

/// A set of object tuples of `arity` (any form) interned as a free relation of `repository`.
inline ygg::FreeRelationView intern_relation(const Value<RelationTag>& value,
                                             std::size_t arity,
                                             ygg::FreeScratchRelations& scratch,
                                             ygg::FreeRelationRepository& repository,
                                             ygg::FreeRelationStorage& storage)
{
    return intern_relation(
        arity,
        [&](ygg::FreeScratchRelation& rows)
        {
            for_each_tuple(value,
                           [&](const auto& values)
                           {
                               rows.insert(values);
                               return true;
                           });
        },
        scratch,
        repository,
        storage);
}

/// A register's or relation call argument's value: its relation, read through the denotation repository's relation
/// repository.
inline ygg::FreeRelationView relation_value(const runir::kr::description_logic::semantics::DenotationRepository& repository,
                                            runir::kr::description_logic::semantics::RelationIdentifier relation)
{ return repository.relation_repository().view(urd::index<ygg::Relation<ygg::Schema>>(relation.value)); }

/// The rows `fill` writes into a relation of `arity` columns, interned as a register's or call argument's value.
template<typename Fill>
runir::kr::description_logic::semantics::RelationIdentifier intern_relation_value(runir::kr::description_logic::semantics::DenotationRepository& repository,
                                                                                 runir::kr::description_logic::semantics::Builder& builder,
                                                                                 std::size_t arity,
                                                                                 Fill&& fill)
{
    const auto interned = intern_relation(arity, fill, builder.scratch_relations(), repository.relation_repository(), builder.relations());
    return runir::kr::description_logic::semantics::RelationIdentifier(interned.index().value);
}

/// A set of object tuples of `arity` (any form) interned as a call argument's value.
inline runir::kr::description_logic::semantics::RelationIdentifier intern_relation_value(runir::kr::description_logic::semantics::DenotationRepository& repository,
                                                                                        runir::kr::description_logic::semantics::Builder& builder,
                                                                                        const Value<RelationTag>& value,
                                                                                        std::size_t arity)
{
    const auto interned = intern_relation(value, arity, builder.scratch_relations(), repository.relation_repository(), builder.relations());
    return runir::kr::description_logic::semantics::RelationIdentifier(interned.index().value);
}

/// A tuple of object values (a sized range of ygg::Value) interned as a relation of its arity holding it alone: a
/// register's value once a rule binds it.
template<typename Values>
runir::kr::description_logic::semantics::RelationIdentifier intern_tuple_value(runir::kr::description_logic::semantics::DenotationRepository& repository,
                                                                              runir::kr::description_logic::semantics::Builder& builder,
                                                                              const Values& values)
{ return intern_relation_value(repository, builder, std::ranges::size(values), [&](ygg::FreeScratchRelation& rows) { rows.insert(values); }); }

/// An empty relation of `arity`: an unbound register's value.
inline runir::kr::description_logic::semantics::RelationIdentifier
empty_relation_value(runir::kr::description_logic::semantics::DenotationRepository& repository, runir::kr::description_logic::semantics::Builder& builder, std::size_t arity)
{ return intern_relation_value(repository, builder, arity, [](ygg::FreeScratchRelation&) {}); }

/// Each tuple of a set of object tuples of `arity` (any form) interned as a relation holding it alone, appended to
/// `result`: the values a load or a choose rule binds a register to. The tuples are copied out first, since interning
/// may move the relations a form reads.
template<typename Identifiers>
void intern_tuple_values(runir::kr::description_logic::semantics::DenotationRepository& repository,
                         runir::kr::description_logic::semantics::Builder& builder,
                         const Value<RelationTag>& value,
                         std::size_t arity,
                         Identifiers& result)
{
    auto values = urd::Store<urd::sequence<ygg::Value>, urd::contiguous>();
    for_each_tuple(value,
                   [&](const auto& tuple)
                   {
                       for (const auto element : tuple)
                           values.push_back(element);
                       return true;
                   });
    // A nullary relation holds the empty tuple or nothing.
    if (arity == 0)
    {
        if (!empty(value))
            result.push_back(intern_tuple_value(repository, builder, std::span<const ygg::Value>()));
        return;
    }
    for (std::size_t begin = 0; begin < values.size(); begin += arity)
        result.push_back(intern_tuple_value(repository, builder, std::span<const ygg::Value>(values.data() + begin, arity)));
}

}  // namespace runir::kr::features

#endif
