// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_GRAMMAR_DERIVATION_RULE_BUILDER_HPP_
#define RUNIR_KR_DL_GRAMMAR_DERIVATION_RULE_BUILDER_HPP_

#include "runir/kr/dl/grammar/derivation_rule_data.hpp"
#include "runir/kr/dl/grammar/derivation_rule_view.hpp"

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
struct builder<runir::kr::dl::grammar::DerivationRule<Category>, C>
{
    urd::key<runir::kr::dl::grammar::DerivationRule<Category>> index;
    urd::child<runir::kr::dl::grammar::NonTerminal<Category>, C> lhs;
    std::vector<runir::kr::dl::operand_child_t<runir::kr::dl::grammar::GrammarFamily, Category, C>> rhs;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"lhs", &builder::lhs>, urd::field<"rhs", &builder::rhs>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::lhs, &builder::rhs> {}; }
};

}  // namespace urd

#endif
