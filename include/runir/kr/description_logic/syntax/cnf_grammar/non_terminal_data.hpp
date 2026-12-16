// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_NON_TERMINAL_DATA_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_SYNTAX_CNF_GRAMMAR_NON_TERMINAL_DATA_HPP_

#include "runir/kr/description_logic/syntax/cnf_grammar/declarations.hpp"

#include <cista/containers/string.h>
#include <string>
#include <tuple>
#include <urd/elements/flat_containers.hpp>
#include <utility>

namespace urd
{

template<runir::kr::description_logic::CategoryTag Category>
struct data<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>>
{
    urd::key<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>> index;
    urd::flat_string name;

    data() = default;

    data(urd::flat_string name_) : index(), name(std::move(name_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"name", &data::name>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>> key() const noexcept
    { return urd::key<runir::kr::description_logic::cnf_grammar::NonTerminal<Category>>(index); }
};

}

#endif
