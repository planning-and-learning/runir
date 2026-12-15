// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/syntax/query_repository.hpp"

#include "runir/kr/relational/syntax/query_builder.hpp"
#include "runir/kr/relational/syntax/query_construction.hpp"
#include "runir/kr/relational/syntax/query_repository_instantiations.hpp"

#include <yggdrasil/formalism/builder_instantiations.hpp>
#include <yggdrasil/formalism/keyed_instantiations.hpp>
#include <yggdrasil/formalism/layer.hpp>
#include <yggdrasil/formalism/relation_repository.hpp>  // the free relations its queries read are viewed here, where every held part is defined
#include <yggdrasil/formalism/symbol_context_impl.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

namespace runir::kr::relational
{
// Numbered as yggdrasil's layers are, from the one process-wide counter, so that no two contexts share a number.
QueryRepository::QueryRepository() : m_index(ygg::next_layer()) {}

QueryRepository::~QueryRepository() = default;
}

// The repository's symbols, which the library's other sources only declare (yggdrasil/formalism/symbol_context.hpp).
YGG_FORMALISM_SYMBOL_CONTEXT(, runir::kr::relational::QueryRepository, 13)
YGG_FORMALISM_BUILDER(, runir::kr::relational::QueryBuilder, 13)
YGG_FORMALISM_INTERNING(, runir::kr::relational::QueryBuilder, 0, 13)
YGG_FORMALISM_INTERNING_ENTRY_DEFINITIONS(runir::kr::relational::QueryBuilder, 0, 13)
