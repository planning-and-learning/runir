// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_CNF_GRAMMAR_SUBSTITUTION_RULE_DATA_HPP_
#define RUNIR_CNF_GRAMMAR_SUBSTITUTION_RULE_DATA_HPP_

#include "runir/kr/dl/cnf_grammar/declarations.hpp"

#include <tuple>
#include <type_traits>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<runir::kr::dl::CategoryTag Category>
struct data<runir::kr::dl::cnf_grammar::SubstitutionRule<Category>>
{
    urd::key<runir::kr::dl::cnf_grammar::SubstitutionRule<Category>> index;
    urd::index<runir::kr::dl::cnf_grammar::NonTerminal<Category>> lhs;
    urd::index<runir::kr::dl::cnf_grammar::NonTerminal<Category>> rhs;

    data() = default;

    data(urd::index<runir::kr::dl::cnf_grammar::NonTerminal<Category>> lhs_, urd::index<runir::kr::dl::cnf_grammar::NonTerminal<Category>> rhs_) :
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

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::lhs, &data::rhs> {}; }

    static constexpr auto cista_members() noexcept { return urd::Members<&data::index, &data::lhs, &data::rhs> {}; }

    [[nodiscard]] urd::key<runir::kr::dl::cnf_grammar::SubstitutionRule<Category>> key() const noexcept
    { return urd::key<runir::kr::dl::cnf_grammar::SubstitutionRule<Category>>(index); }
};

}

#endif
