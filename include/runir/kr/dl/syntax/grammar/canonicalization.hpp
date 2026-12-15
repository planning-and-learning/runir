// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_GRAMMAR_CANONICALIZATION_HPP_
#define RUNIR_KR_DL_SYNTAX_GRAMMAR_CANONICALIZATION_HPP_

#include "runir/kr/dl/syntax/canonicalization.hpp"
#include "runir/kr/dl/syntax/grammar/declarations.hpp"
#include "runir/kr/dl/syntax/grammar/derivation_rule_data.hpp"
#include "runir/kr/dl/syntax/grammar/grammar_data.hpp"
#include "runir/kr/dl/syntax/grammar/non_terminal_data.hpp"
#include "runir/kr/dl/syntax/numerical_data.hpp"

#include <algorithm>
#include <urd/elements/canonical.hpp>

namespace runir::kr::dl::grammar
{

template<runir::kr::dl::CategoryTag Category>
inline bool is_canonical(const urd::data<DerivationRule<Category>>& data)
{ return urd::is_canonical(data.rhs); }

template<runir::kr::dl::CategoryTag Category>
inline void canonicalize(urd::data<DerivationRule<Category>>& data)
{ urd::canonicalize(data.rhs); }

inline bool is_canonical(const urd::data<GrammarTag>& data)
{
    return urd::is_canonical(data.concept_derivation_rules) && urd::is_canonical(data.role_derivation_rules) && urd::is_canonical(data.boolean_derivation_rules)
           && urd::is_canonical(data.numerical_derivation_rules);
}

inline void canonicalize(urd::data<GrammarTag>& data)
{
    urd::canonicalize(data.concept_derivation_rules);
    urd::canonicalize(data.role_derivation_rules);
    urd::canonicalize(data.boolean_derivation_rules);
    urd::canonicalize(data.numerical_derivation_rules);
}

}  // namespace runir::kr::dl::grammar

#endif
