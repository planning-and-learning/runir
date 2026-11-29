// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_GRAMMAR_PARSER_HPP_
#define RUNIR_KR_DL_GRAMMAR_PARSER_HPP_

#include "runir/kr/dl/grammar/declarations.hpp"

#include <string>
#include <tyr/formalism/planning/declarations.hpp>

namespace runir::kr::dl::grammar
{

GrammarView parse_grammar(const std::string& description, tyr::formalism::DomainView domain, ConstructorRepository& repository);

}  // namespace runir::kr::dl::grammar

#endif
