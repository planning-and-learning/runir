// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_REPOSITORY_IMPL_HPP_
#define RUNIR_KR_RELATIONAL_EXPRESSION_SYNTAX_REPOSITORY_IMPL_HPP_

// How the repository prepares a record for inserting it (prepare_for_insert): seen only by the source that instantiates
// the repository's inserts and finds (src/kr/relational/expression/syntax/repository.cpp), so that the query plans'
// construction (query_construction.hpp) stays out of the files that only read and insert through it.

#include "runir/kr/relational/expression/syntax/query_construction.hpp"
#include "runir/kr/relational/expression/syntax/repository.hpp"

#include <urd/elements/canonical.hpp>

namespace runir::kr::relational::expression
{
template<typename T>
    requires ygg::formalism::SupportsSymbol<Repository, T>
void prepare_for_insert(const Repository& repository, urd::data<T>& data)
{
    using urd::canonicalize;  // the default, for a kind without a canonical form of its own
    canonicalize(data);
    detail::prepare_for_insert(repository, data);
}
}  // namespace runir::kr::relational::expression

#endif
