// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/indexicals/syntax/parser/parser_def.hpp"

namespace runir::kr::indexicals::parser::rules
{

BOOST_SPIRIT_INSTANTIATE(register_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(argument_type<RelationTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(argument_type<BooleanTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(argument_type<NumericalTag>, iterator_type, context_type)

}  // namespace runir::kr::indexicals::parser::rules
