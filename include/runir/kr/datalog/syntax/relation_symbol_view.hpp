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
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    [[nodiscard]] size_t id() const { return self().template member<&urd::record_of<V>::id>(); }

    [[nodiscard]] size_t arity() const { return self().template member<&urd::record_of<V>::arity>(); }

    [[nodiscard]] bool input() const { return self().template member<&urd::record_of<V>::input>(); }

    [[nodiscard]] size_t input_slot() const { return self().template member<&urd::record_of<V>::input_slot>(); }

    [[nodiscard]] std::string_view name() const noexcept { return std::string_view(self().template member<&urd::record_of<V>::name>()); }

    [[nodiscard]] bool weighted() const { return self().template member<&urd::record_of<V>::weighted>(); }
};

}  // namespace urd

namespace runir::kr::datalog
{
using RelationSymbolView = urd::index_view<RelationSymbol, Repository>;
}  // namespace runir::kr::datalog

#endif
