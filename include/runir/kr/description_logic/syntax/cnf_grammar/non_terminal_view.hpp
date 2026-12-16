// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_NON_TERMINAL_VIEW_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_NON_TERMINAL_VIEW_HPP_

#include "runir/kr/description_logic/syntax/cnf_grammar/non_terminal_data.hpp"

#include <urd/elements/view.hpp>

namespace urd
{
template<runir::kr::description_logic::CategoryTag Category, typename V>
struct view_mixin<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    const auto& name() const noexcept { return self().template member<&urd::record_of<V>::name>(); }
};
}  // namespace urd

#endif
