// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_TRANSLATE_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_TRANSLATE_HPP_

#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/description_logic/syntax/grammar/declarations.hpp"

namespace runir::kr::description_logic::cnf_grammar
{

GrammarView translate(const runir::kr::description_logic::grammar::GrammarView& grammar, Repository& repository);

}  // namespace runir::kr::description_logic::cnf_grammar

#endif
