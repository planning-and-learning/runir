// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_RELATION_SYMBOL_VIEW_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_RELATION_SYMBOL_VIEW_HPP_

#include "runir/kr/datalog/syntax/relation_symbol_data.hpp"

#include <span>
#include <string_view>
#include <urd/elements/view.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::datalog::RelationSymbol, V>
{
    [[nodiscard]] size_t id() const { return member<&record_of<V>::id>(*this); }

    [[nodiscard]] size_t arity() const { return member<&record_of<V>::arity>(*this); }

    [[nodiscard]] bool input() const { return member<&record_of<V>::input>(*this); }

    [[nodiscard]] size_t input_slot() const { return member<&record_of<V>::input_slot>(*this); }

    [[nodiscard]] std::string_view name() const noexcept { return std::string_view(member<&record_of<V>::name>(*this)); }

    [[nodiscard]] bool weighted() const { return member<&record_of<V>::weighted>(*this); }
};

}  // namespace urd

#endif
