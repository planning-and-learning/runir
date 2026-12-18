// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_RELATION_SYMBOL_BUILDER_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_RELATION_SYMBOL_BUILDER_HPP_

#include "runir/kr/datalog/syntax/relation_symbol_data.hpp"
#include "runir/kr/datalog/syntax/relation_symbol_view.hpp"

#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <urd/repr/sequences/sequence.hpp>
#include <urd/store.hpp>

namespace urd
{

/// The builder of RelationSymbol: its record's members, each the counterpart of its record's.
template<typename C>
struct builder<runir::kr::datalog::RelationSymbol, C>
{
    urd::key<runir::kr::datalog::RelationSymbol> index;
    size_t id {};
    size_t arity {};
    bool input {};
    size_t input_slot {};
    urd::flat_string name;
    bool weighted {};

    static constexpr auto fields() noexcept
    {
        return urd::Fields<urd::field<"id", &builder::id>,
                           urd::field<"arity", &builder::arity>,
                           urd::field<"input", &builder::input>,
                           urd::field<"input_slot", &builder::input_slot>,
                           urd::field<"name", &builder::name>,
                           urd::field<"weighted", &builder::weighted>> {};
    }
};

}  // namespace urd

#endif
