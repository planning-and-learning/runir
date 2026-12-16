// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_CANONICALIZATION_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_CANONICALIZATION_HPP_

#include "runir/kr/description_logic/syntax/canonicalization.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/derivation_rule_data.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/grammar_data.hpp"
#include "runir/kr/description_logic/syntax/cnf_grammar/substitution_rule_data.hpp"
#include "runir/kr/description_logic/syntax/role_data.hpp"

#include <urd/elements/canonical.hpp>

namespace runir::kr::description_logic::cnf_grammar
{

inline bool is_canonical(const urd::data<Grammar>& data)
{
    return urd::is_canonical(data.concept_derivation_rules) && urd::is_canonical(data.role_derivation_rules)
           && urd::is_canonical(data.concept_substitution_rules) && urd::is_canonical(data.role_substitution_rules);
}

inline void canonicalize(urd::data<Grammar>& data)
{
    urd::canonicalize(data.concept_derivation_rules);
    urd::canonicalize(data.role_derivation_rules);
    urd::canonicalize(data.concept_substitution_rules);
    urd::canonicalize(data.role_substitution_rules);
}

}  // namespace runir::kr::description_logic::cnf_grammar

#endif
