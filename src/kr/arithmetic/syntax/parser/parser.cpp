// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/arithmetic/syntax/parser/parser_def.hpp"

namespace runir::kr::arithmetic::parser::rules
{

BOOST_SPIRIT_INSTANTIATE(term_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(comparison_type, iterator_type, context_type)

}  // namespace runir::kr::arithmetic::parser::rules
