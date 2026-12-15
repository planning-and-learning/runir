// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_TRANSLATE_HPP_
#define RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_TRANSLATE_HPP_

#include "runir/kr/dl/syntax/cnf_grammar/declarations.hpp"
#include "runir/kr/dl/syntax/grammar/declarations.hpp"

namespace runir::kr::dl::cnf_grammar
{

GrammarView translate(const runir::kr::dl::grammar::GrammarView& grammar, ConstructorRepository& repository);

}  // namespace runir::kr::dl::cnf_grammar

#endif
