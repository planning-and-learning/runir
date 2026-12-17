// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_RELATIONS_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_RELATIONS_HPP_

#include "runir/kr/features/semantics/value_builder.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"
#include "runir/kr/features/semantics/values.hpp"

#include <cstddef>
#include <ranges>
#include <span>
#include <urd/elements/copy.hpp>
#include <urd/elements/pack.hpp>
#include <urd/elements/view.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <yggdrasil/formalism/column_layout.hpp>
#include <yggdrasil/formalism/copy.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/scratch_relation.hpp>
#include <yggdrasil/formalism/values.hpp>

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

/// A relation call argument's or a history's value: its relation, read through the value repository.
inline ygg::FreeRelationView relation_value(const ValueRepository& repository, RelationIdentifier relation)
{ return repository.view(urd::index<ygg::Relation<ygg::Schema>>(relation.value)); }

/// The rows `fill` writes into a relation of `arity` columns, interned as a relation call argument's or a history's
/// value.
template<typename Fill>
RelationIdentifier intern_relation_value(ValueRepository& repository, ValueBuilder& builder, std::size_t arity, Fill&& fill)
{
    const auto interned = intern_relation(arity, fill, builder.scratch_relations(), repository, builder.relations());
    return RelationIdentifier(interned.index().value);
}

/// A set of object tuples of `arity` (any form) interned as a relation call argument's value.
inline RelationIdentifier intern_relation_value(ValueRepository& repository, ValueBuilder& builder, const Value<RelationTag>& value, std::size_t arity)
{
    const auto interned = intern_relation(value, arity, builder.scratch_relations(), repository, builder.relations());
    return RelationIdentifier(interned.index().value);
}

/// An empty relation of `arity`: an empty history.
inline RelationIdentifier empty_relation_value(ValueRepository& repository, ValueBuilder& builder, std::size_t arity)
{ return intern_relation_value(repository, builder, arity, [](ygg::FreeScratchRelation&) {}); }

/// The interned schema of rows of values of these column types (ygg::TypeId).
template<std::ranges::input_range Types>
urd::index_view<ygg::Schema, ValueRepository> value_schema(const Types& types, ValueRepository& repository, ValueBuilder& builder)
{
    auto schema = builder.relations().template checkout<ygg::Schema>();
    schema->column_types.clear();
    for (const auto type : types)
        schema->column_types.push_back(type);
    return repository.insert(*schema, builder.relations()).first;
}

/// A row of values written from one read in any form (its schema and its values), its own index cleared.
template<urd::ReadsAs<ValueRow> R>
ValueRowBuilder& assign_row(ValueRowBuilder& target, const R& source)
{
    urd::visit_view(source, [&target](const auto& row) { urd::build_from(row, target); });
    target.index = {};
    return target;
}

/// Whether the register whose bound flag is column `column` of a row of registers (a view of one form) is bound; its
/// objects follow the flag.
template<typename Row>
bool register_bound(const Row& registers, std::size_t column)
{ return ygg::decode_value<bool>(registers.value(column)); }

}  // namespace runir::kr::features

#endif
