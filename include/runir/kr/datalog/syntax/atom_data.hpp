// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_ATOM_DATA_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_ATOM_DATA_HPP_

#include "runir/kr/datalog/declarations.hpp"

#include <cstddef>
#include <span>
#include <string_view>
#include <urd/elements/flat_containers.hpp>
#include <urd/elements/index.hpp>
#include <urd/repr/sequences/flat_sequence.hpp>
#include <urd/store.hpp>
#include <utility>

namespace urd
{

template<>
struct data<runir::kr::datalog::Atom>
{
    urd::key<runir::kr::datalog::Atom> index;
    urd::index<runir::kr::datalog::RelationSymbol> relation;
    urd::Store<urd::sequence<runir::kr::datalog::Term>, urd::flat> terms;

    data() = default;

    data(urd::index<runir::kr::datalog::RelationSymbol> relation_, urd::Store<urd::sequence<runir::kr::datalog::Term>, urd::flat> terms_) :
        relation(relation_),
        terms(std::move(terms_))
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) = default;
    data& operator=(data&& other) = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"relation", &data::relation>, urd::field<"terms", &data::terms>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::datalog::Atom> key() const noexcept { return urd::key<runir::kr::datalog::Atom>(index); }
};

}  // namespace urd

#endif
