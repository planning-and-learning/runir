// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_REPOSITORY_IMPL_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_REPOSITORY_IMPL_HPP_

// How the repository prepares a record for inserting it (prepare_for_insert): seen only by the sources that instantiate
// the repository's inserts and finds (src/kr/description_logic/repository*.cpp), which its header declares (repository.hpp), so that
// the derived metadata (construction_metadata.hpp) stays out of the files that only read and insert through it.

#include "runir/kr/description_logic/syntax/canonicalization.hpp"
#include "runir/kr/description_logic/syntax/construction_metadata.hpp"
#include "runir/kr/description_logic/syntax/repository.hpp"

namespace runir::kr::description_logic
{

template<typename T>
    requires ygg::formalism::SupportsSymbol<Repository, T>
void prepare_for_insert(const Repository& repository, urd::data<T>& data)
{
    using urd::canonicalize;  // the default, for a kind without a canonical form of its own
    canonicalize(data);
    detail::prepare(data, repository);
}

}

#endif
