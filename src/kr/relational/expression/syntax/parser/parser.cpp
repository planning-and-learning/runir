// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/relational/expression/syntax/parser/parser_def.hpp"

namespace runir::kr::relational::expression::parser::rules
{

BOOST_SPIRIT_INSTANTIATE(query_type, iterator_type, context_type)

}  // namespace runir::kr::relational::expression::parser::rules
