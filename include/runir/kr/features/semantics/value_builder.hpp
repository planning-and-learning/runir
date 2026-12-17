// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_VALUE_BUILDER_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_VALUE_BUILDER_HPP_

#include "runir/kr/features/semantics/declarations.hpp"
#include "runir/kr/features/semantics/value_repository.hpp"

#include <urd/elements/view.hpp>
#include <variant>
#include <yggdrasil/formalism/builder.hpp>
#include <yggdrasil/formalism/columns_builder.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/relation_builder.hpp>
#include <yggdrasil/formalism/row_builder.hpp>
#include <yggdrasil/formalism/schema_builder.hpp>
#include <yggdrasil/formalism/scratch_relation.hpp>

namespace runir::kr::features
{

/// The builders and scratch records of the value repository: free relations'.
using ValueRelationStorage = ygg::FreeRelationStorage;

/// A row of values being written.
using ValueRowBuilder = urd::builder<ValueRow, ValueRepository>;
/// A row of values being written, read through the value repository.
using ValueRowBuilderView = urd::borrowed_view<ValueRow, ValueRepository, ValueRowBuilder>;
/// A row of values as a child holds it, read: the view of its form (interned, or built).
using ValueRowRead = std::variant<ValueRowView, ValueRowBuilderView>;

class ValueBuilder
{
private:
    ValueRelationStorage m_relations;
    ygg::FreeScratchRelations m_scratch_relations;

public:
    /// The storage of the value repository's builders and scratch records (rows, relations, their schemas).
    [[nodiscard]] ValueRelationStorage& relations() noexcept { return m_relations; }

    /// The scratch relations a relation is filled in before it is interned (relation call arguments, histories), or
    /// read as it is (a register's value).
    [[nodiscard]] ygg::FreeScratchRelations& scratch_relations() noexcept { return m_scratch_relations; }
};

}  // namespace runir::kr::features

#endif
