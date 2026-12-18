// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/measures/syntax/parser/parser_def.hpp"

namespace runir::kr::measures::parser::rules
{

BOOST_SPIRIT_INSTANTIATE(measure_type<NonemptyTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(measure_type<CountTag>, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(measure_type<MinTag>, iterator_type, context_type)

}  // namespace runir::kr::measures::parser::rules
