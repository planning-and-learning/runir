// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_RELATIONAL_EXPRESSION_MODULE_HPP_
#define PYRUNIR_KR_RELATIONAL_EXPRESSION_MODULE_HPP_

#include <nanobind/nanobind.h>

namespace runir::kr::relational::expression
{

namespace nb = nanobind;

/// The relational expressions (queries and their columns) and their repository, which a policy repository holds.
void bind_module_definitions(nb::module_& m);

/// Their serialization (index views of the expression repository).
void bind_serialization();

}  // namespace runir::kr::relational::expression

#endif
