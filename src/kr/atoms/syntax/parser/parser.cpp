// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/atoms/syntax/parser/parser_def.hpp"

namespace runir::kr::atoms::parser::rules
{
BOOST_SPIRIT_INSTANTIATE(atoms_type, iterator_type, context_type)
}  // namespace runir::kr::atoms::parser::rules
