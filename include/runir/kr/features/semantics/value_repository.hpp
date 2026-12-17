// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SEMANTICS_VALUE_REPOSITORY_HPP_
#define RUNIR_KR_FEATURES_SEMANTICS_VALUE_REPOSITORY_HPP_

#include "runir/kr/features/semantics/declarations.hpp"

#include <memory>
#include <runir/kr/relational/semantics/relation_view.hpp>
#include <tyr/formalism/repository.hpp>
#include <urd/elements/view.hpp>
#include <yggdrasil/formalism/free_relations.hpp>
#include <yggdrasil/formalism/relation_repository.hpp>
#include <yggdrasil/formalism/row_view.hpp>
#include <yggdrasil/formalism/schema_view.hpp>

namespace runir::kr::features
{

/// Feature values kept beyond an evaluation: free relations (relation call arguments, histories) and rows of values
/// (ValueRow: registers, call arguments). Whoever keeps a value interns it here; evaluation does not.
using ValueRepository = ygg::FreeRelationRepository;
using ValueRepositoryPtr = std::shared_ptr<ValueRepository>;

/// A row of values interned in the value repository.
using ValueRowView = urd::index_view<ValueRow, ValueRepository, ValueRowKey>;

}  // namespace runir::kr::features

#endif
