// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "kr/policy/syntax/parser/parser_def.hpp"

namespace runir::kr::policy::parser
{

using iterator_type = ygg::diagnostics::StringIterator;
using context_type = ygg::diagnostics::StringParserContext;

BOOST_SPIRIT_INSTANTIATE(module_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(program_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(module_root_type, iterator_type, context_type)
BOOST_SPIRIT_INSTANTIATE(program_root_type, iterator_type, context_type)

module_root_type const& module_root_parser() { return module_root; }

program_root_type const& program_root_parser() { return program_root; }

}  // namespace runir::kr::policy::parser
