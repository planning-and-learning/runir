// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_SUBSTITUTION_RULE_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_SUBSTITUTION_RULE_DATA_HPP_

#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"

#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<runir::kr::description_logic::CategoryTag Category>
struct data<runir::kr::description_logic::cnf_grammar::SubstitutionRule<Category>>
{
    urd::key<runir::kr::description_logic::cnf_grammar::SubstitutionRule<Category>> index;
    urd::index<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>> lhs;
    urd::index<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>> rhs;

    data() = default;

    data(urd::index<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>> lhs_, urd::index<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>> rhs_) :
        index(),
        lhs(std::move(lhs_)),
        rhs(std::move(rhs_))
    {
    }

    static constexpr bool copyable() noexcept
    {
        static_assert(std::is_trivially_copyable_v<data>, "a copyable record is trivially copyable");
        return true;
    }

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"lhs", &data::lhs>, urd::field<"rhs", &data::rhs>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::cnf_grammar::SubstitutionRule<Category>> key() const noexcept
    { return urd::key<runir::kr::description_logic::cnf_grammar::SubstitutionRule<Category>>(index); }
};

}

#endif
