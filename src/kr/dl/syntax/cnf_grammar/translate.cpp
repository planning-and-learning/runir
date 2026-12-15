// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#include "runir/kr/dl/syntax/cnf_grammar/constructor_repository.hpp"
#include "runir/kr/dl/syntax/grammar/constructor_repository.hpp"
#include "translate_impl.hpp"

namespace runir::kr::dl::cnf_grammar
{

GrammarView translate(const runir::kr::dl::grammar::GrammarView& grammar, ConstructorRepository& repository)
{ return detail::translate_impl(grammar, repository); }

}  // namespace runir::kr::dl::cnf_grammar
