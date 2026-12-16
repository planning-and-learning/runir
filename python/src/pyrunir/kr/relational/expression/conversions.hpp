// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef PYRUNIR_KR_RELATIONAL_EXPRESSION_CONVERSIONS_HPP_
#define PYRUNIR_KR_RELATIONAL_EXPRESSION_CONVERSIONS_HPP_

// The conversions from Python of the builders of the relational expressions: declared here, instantiated once in conversions.cpp (brokkr's template
// rule T5).

#include "pyrunir/module.hpp"

#include <runir/kr/relational/expression/syntax/repository.hpp>
#include <urd/python/conversion_instantiations.hpp>
#include <yggdrasil/formalism/symbol_context_instantiations.hpp>

URD_PYTHON_CONVERSIONS(extern, runir::kr::relational::expression::Repository, ygg::formalism::symbol_types_t<runir::kr::relational::expression::Repository>, 23)

#endif
