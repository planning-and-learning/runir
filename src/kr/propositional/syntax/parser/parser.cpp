// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/propositional/syntax/parser/parser_def.hpp"

namespace runir::kr::propositional::parser::rules
{

BOOST_SPIRIT_INSTANTIATE(proposition_type, iterator_type, context_type)

}  // namespace runir::kr::propositional::parser::rules
