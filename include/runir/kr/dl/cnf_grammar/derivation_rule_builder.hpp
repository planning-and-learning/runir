// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_CNF_GRAMMAR_DERIVATION_RULE_BUILDER_HPP_
#define RUNIR_KR_DL_CNF_GRAMMAR_DERIVATION_RULE_BUILDER_HPP_

#include "runir/kr/dl/cnf_grammar/derivation_rule_data.hpp"
#include "runir/kr/dl/cnf_grammar/derivation_rule_view.hpp"

#include <optional>
#include <urd/elements/pack.hpp>
#include <urd/elements/children.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of DerivationRule: its record's members, each the counterpart of its record's.
template<runir::kr::dl::CategoryTag Category, typename C>
struct builder<runir::kr::dl::cnf_grammar::DerivationRule<Category>, C>
{
    urd::key<runir::kr::dl::cnf_grammar::DerivationRule<Category>> index;
    urd::child<runir::kr::dl::cnf_grammar::NonTerminal<Category>, C> lhs;
    urd::child_variant<runir::kr::dl::RecordTypes<runir::kr::dl::cnf_grammar::CnfGrammarFamily, Category>, C> rhs;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"lhs", &builder::lhs>, urd::field<"rhs", &builder::rhs>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::lhs, &builder::rhs> {}; }
};

}  // namespace urd

#endif
