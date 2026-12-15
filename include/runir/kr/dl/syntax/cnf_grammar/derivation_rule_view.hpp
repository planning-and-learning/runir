// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_DERIVATION_RULE_VIEW_HPP_
#define RUNIR_KR_DL_SYNTAX_CNF_GRAMMAR_DERIVATION_RULE_VIEW_HPP_

#include "runir/kr/dl/syntax/cnf_grammar/derivation_rule_data.hpp"
#include "runir/kr/dl/syntax/cnf_grammar/non_terminal_view.hpp"

#include <urd/elements/view.hpp>

namespace urd
{
template<runir::kr::dl::CategoryTag Category, typename V>
struct view_mixin<runir::kr::dl::cnf_grammar::DerivationRule<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    auto lhs() const noexcept { return self().template member<&urd::record_of<V>::lhs>(); }

    auto rhs() const noexcept { return self().template member<&urd::record_of<V>::rhs>(); }
};
}  // namespace urd

#endif
