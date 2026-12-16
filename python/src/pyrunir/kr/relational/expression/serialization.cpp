// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "pyrunir/kr/relational/expression/module.hpp"

#include <runir/kr/relational/expression/syntax/query_view.hpp>
#include <runir/kr/relational/expression/syntax/repository.hpp>
#include <yggdrasil/python/serialization.hpp>

namespace runir::kr::relational::expression
{

void bind_serialization() { ygg::python::bind_serialization(ygg::python::index_views<Repository, RepositoryTypes> {}); }

}  // namespace runir::kr::relational::expression
