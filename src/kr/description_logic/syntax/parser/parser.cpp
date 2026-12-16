// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/parser/parser_def.hpp"

namespace runir::kr::description_logic::parser::rules
{

BOOST_SPIRIT_INSTANTIATE(concept_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(role_type, iterator_type, context_type)

}  // namespace runir::kr::description_logic::parser::rules
