// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/description_logic/syntax/cnf_grammar/repository.hpp"
#include "runir/kr/description_logic/syntax/grammar/repository.hpp"
#include "translate_impl.hpp"

namespace runir::kr::description_logic::cnf_grammar
{

GrammarView translate(const runir::kr::description_logic::grammar::GrammarView& grammar, Repository& repository)
{ return detail::translate_impl(grammar, repository); }

}  // namespace runir::kr::description_logic::cnf_grammar
