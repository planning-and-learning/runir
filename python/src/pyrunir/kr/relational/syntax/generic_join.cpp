// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/module.hpp"

#include <urd/python/sequences/sequence.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace runir::kr::relational
{
void bind_query_generic_join(nb::module_& m, RepositoryBinding& repository) { bind_query_operation<QueryGenericJoinTag>(m, repository); }

}  // namespace runir::kr::relational
