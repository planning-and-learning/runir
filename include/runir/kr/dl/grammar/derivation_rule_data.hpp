// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_GRAMMAR_DERIVATION_RULE_DATA_HPP_
#define RUNIR_GRAMMAR_DERIVATION_RULE_DATA_HPP_

#include "runir/kr/dl/grammar/declarations.hpp"

#include <cista/containers/vector.h>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>
#include <vector>

namespace urd
{

template<runir::kr::dl::CategoryTag Category>
struct data<runir::kr::dl::grammar::DerivationRule<Category>>
{
    urd::key<runir::kr::dl::grammar::DerivationRule<Category>> index;
    urd::index<runir::kr::dl::grammar::NonTerminal<Category>> lhs;
    urd::flat_vector<runir::kr::dl::grammar::ConstructorOrNonTerminal<Category>> rhs;
    data() = default;

    data(urd::index<runir::kr::dl::grammar::NonTerminal<Category>> lhs_, urd::flat_vector<runir::kr::dl::grammar::ConstructorOrNonTerminal<Category>> rhs_) :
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

    static constexpr auto identifying_members() noexcept { return urd::Members<&data::lhs, &data::rhs> {}; }

    static constexpr auto cista_members() noexcept { return urd::Members<&data::index, &data::lhs, &data::rhs> {}; }

    [[nodiscard]] urd::key<runir::kr::dl::grammar::DerivationRule<Category>> key() const noexcept
    { return urd::key<runir::kr::dl::grammar::DerivationRule<Category>>(index); }
};

}  // namespace urd

#endif
