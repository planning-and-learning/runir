// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_CNF_GRAMMAR_CANONICALIZATION_HPP_
#define RUNIR_CNF_GRAMMAR_CANONICALIZATION_HPP_

#include "runir/kr/dl/canonicalization.hpp"
#include "runir/kr/dl/cnf_grammar/derivation_rule_data.hpp"
#include "runir/kr/dl/cnf_grammar/grammar_data.hpp"
#include "runir/kr/dl/cnf_grammar/substitution_rule_data.hpp"
#include "runir/kr/dl/numerical_data.hpp"

#include <urd/elements/canonical.hpp>

namespace runir::kr::dl::cnf_grammar
{

inline bool is_canonical(const urd::data<Grammar>& data)
{
    return urd::is_canonical(data.concept_derivation_rules) && urd::is_canonical(data.role_derivation_rules) && urd::is_canonical(data.boolean_derivation_rules)
           && urd::is_canonical(data.numerical_derivation_rules) && urd::is_canonical(data.concept_substitution_rules)
           && urd::is_canonical(data.role_substitution_rules) && urd::is_canonical(data.boolean_substitution_rules)
           && urd::is_canonical(data.numerical_substitution_rules);
}

inline void canonicalize(urd::data<Grammar>& data)
{
    urd::canonicalize(data.concept_derivation_rules);
    urd::canonicalize(data.role_derivation_rules);
    urd::canonicalize(data.boolean_derivation_rules);
    urd::canonicalize(data.numerical_derivation_rules);
    urd::canonicalize(data.concept_substitution_rules);
    urd::canonicalize(data.role_substitution_rules);
    urd::canonicalize(data.boolean_substitution_rules);
    urd::canonicalize(data.numerical_substitution_rules);
}

}  // namespace runir::kr::dl::cnf_grammar

#endif
