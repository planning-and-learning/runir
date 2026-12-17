// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_DECLARATIONS_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_DECLARATIONS_HPP_

#include "runir/kr/features/declarations.hpp"

#include <cstddef>
#include <string_view>
#include <urd/elements/concepts.hpp>
#include <urd/elements/flat_containers_decl.hpp>
#include <yggdrasil/formalism/declarations.hpp>

namespace runir::kr::features
{

/// A relation of the value repository, by index: the value of a relation call argument or of a history. Kept as a
/// number (its views read it as it is), so that a row of values holds it in a column.
struct RelationSlot
{
    static constexpr std::string_view name = "RelationSlot";
};

using RelationIdentifier = urd::index<RelationSlot>;

/// A row of values kept beyond an evaluation, in the value repository: a module's registers (each its bound flag, then
/// its objects: RegisterIdentifier the first column), or its call arguments (relations as RelationIdentifier, then
/// bools, then numbers: ArgumentIdentifier<C> the column), or a call's effect values (in effect order). A free
/// relation's row, in the pool of its Schema.
using ValueRow = ygg::Row<ygg::Schema>;
using ValueRowKey = urd::key<ygg::Schema, ValueRow>;

class ValueBuilder;

}  // namespace runir::kr::features

/// Relation identifiers are positions, not references to stored records: a view reads them as they are.
template<>
struct urd::resolution<runir::kr::features::RelationIdentifier> : urd::resolution<std::size_t>
{
    template<typename C>
    static const runir::kr::features::RelationIdentifier& of(const runir::kr::features::RelationIdentifier& at, const C& /*context*/) noexcept
    { return at; }  // NOLINT(bugprone-return-const-ref-from-parameter): the member lives in the record
};

#endif
