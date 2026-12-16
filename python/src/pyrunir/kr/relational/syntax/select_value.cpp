// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "bindings.hpp"
#include "pyrunir/kr/description_logic/conversions.hpp"
#include "pyrunir/module.hpp"

namespace runir::kr::relational
{
void bind_query_select_value(nb::module_& m, RepositoryBinding& repository) { bind_query_operation<QuerySelectValueTag>(m, repository); }

}  // namespace runir::kr::relational
