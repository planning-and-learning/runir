// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_DERIVATION_RULE_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_GRAMMAR_DERIVATION_RULE_DATA_HPP_

#include "runir/kr/description_logic/syntax/grammar/declarations.hpp"

#include <cista/containers/vector.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/store.hpp>
#include <utility>
#include <vector>

namespace urd
{

template<runir::kr::description_logic::CategoryTag Category>
struct data<runir::kr::description_logic::grammar::DerivationRule<Category>>
{
    urd::key<runir::kr::description_logic::grammar::DerivationRule<Category>> index;
    urd::index<runir::kr::description_logic::grammar::NonTerminal<Category>> lhs;
    urd::Store<urd::sequence<runir::kr::description_logic::grammar::ConstructorOrNonTerminal<Category>>, urd::flat> rhs;
    data() = default;

    data(urd::index<runir::kr::description_logic::grammar::NonTerminal<Category>> lhs_,
         urd::Store<urd::sequence<runir::kr::description_logic::grammar::ConstructorOrNonTerminal<Category>>, urd::flat> rhs_) :
        index(),
        lhs(std::move(lhs_)),
        rhs(std::move(rhs_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"lhs", &data::lhs>, urd::field<"rhs", &data::rhs>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::grammar::DerivationRule<Category>> key() const noexcept
    { return urd::key<runir::kr::description_logic::grammar::DerivationRule<Category>>(index); }
};

}  // namespace urd

#endif
