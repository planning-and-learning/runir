// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_DERIVATION_RULE_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_DERIVATION_RULE_BUILDER_HPP_

#include "runir/kr/description_logic/syntax/grammar/derivation_rule_data.hpp"
#include "runir/kr/description_logic/syntax/grammar/derivation_rule_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <variant>

namespace urd
{

/// The builder of DerivationRule: its record's members, each the counterpart of its record's.
template<runir::kr::description_logic::CategoryTag Category, typename C>
struct builder<runir::kr::description_logic::grammar::DerivationRule<Category>, C>
{
    urd::key<runir::kr::description_logic::grammar::DerivationRule<Category>> index;
    urd::child<runir::kr::description_logic::grammar::NonTerminal<Category>, C> lhs;
    urd::Store<urd::sequence<runir::kr::description_logic::operand_child_t<runir::kr::description_logic::grammar::GrammarFamily, Category, C>>> rhs;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"lhs", &builder::lhs>, urd::field<"rhs", &builder::rhs>> {}; }
};

}  // namespace urd

#endif
