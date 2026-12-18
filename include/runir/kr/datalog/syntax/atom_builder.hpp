// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_ATOM_BUILDER_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_ATOM_BUILDER_HPP_

#include "runir/kr/datalog/syntax/atom_data.hpp"
#include "runir/kr/datalog/syntax/atom_view.hpp"
#include "runir/kr/datalog/syntax/relation_symbol_builder.hpp"

#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace urd
{

/// The builder of Atom: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::datalog::Atom, C>
{
    urd::key<runir::kr::datalog::Atom> index;
    urd::child<runir::kr::datalog::RelationSymbol, C> relation;
    urd::Store<urd::sequence<runir::kr::datalog::Term>> terms;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"relation", &builder::relation>, urd::field<"terms", &builder::terms>> {}; }
};

}  // namespace urd

#endif
