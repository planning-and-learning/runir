// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SEMANTICS_INTERNING_HPP_
#define RUNIR_KR_DL_SEMANTICS_INTERNING_HPP_

#include "runir/kr/dl/semantics/builder.hpp"
#include "runir/kr/dl/semantics/denotation_repository.hpp"

#include <span>
#include <urd/elements/flat_containers.hpp>

namespace runir::kr::dl::semantics
{

/// `destination` holding `source` (a denotation or a builder's view of one): a concept's or role's words copied into
/// its own (its buffer kept; `storage` holds no words of it).
template<CategoryTag Category, typename Source>
    requires DenotationViewConcept<Source, Category>
DenotationBuilder<Category>& assign(DenotationBuilder<Category>& destination, Source source, RecordStorage& /*storage*/)
{
    if constexpr (ConceptOrRoleTag<Category>)
    {
        const auto bits = source.values().bits();
        destination.num_objects = bits.num_objects();
        destination.values = bits;
    }
    else
        destination.value = source.value();
    destination.index = {};
    return destination;
}

/// `source` under new columns (the same pool and rows) in the denotation repository's relation repository, from
/// `builder`.
[[nodiscard]] inline QueryDenotationView
rename(DenotationRepository& repository, QueryDenotationView source, std::span<const ygg::ColumnLayout> labels, Builder& builder)
{
    auto& relations = repository.get_relation_repository();
    auto& storage = builder.relations();
    auto relation = storage.template scratch<ygg::Relation<ygg::Schema>>();
    relation->pool = source.pool().index();
    for (const auto row : source.rows())
        relation->rows.push_back(row.index());
    auto columns = storage.template scratch<ygg::Columns>();
    columns->values.set(labels.begin(), labels.end());
    urd::assign(relation->layout, relations.insert(*columns).first.index());
    return relations.insert(*relation).first;
}

}  // namespace runir::kr::dl::semantics

#endif
