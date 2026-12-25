// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_RULE_VIEW_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_RULE_VIEW_HPP_

#include "runir/kr/datalog/syntax/rule_data.hpp"

#include <span>
#include <string_view>
#include <urd/elements/view.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::datalog::Rule, V>
{
    [[nodiscard]] auto head() const { return member<&record_of<V>::head>(*this); }

    [[nodiscard]] auto atoms() const { return member<&record_of<V>::atoms>(*this); }

    [[nodiscard]] auto negated() const { return member<&record_of<V>::negated>(*this); }

    [[nodiscard]] std::span<const runir::kr::datalog::Comparison> comparisons() const
    { return { member<&record_of<V>::comparisons>(*this).data(), member<&record_of<V>::comparisons>(*this).size() }; }

    [[nodiscard]] auto aggregates() const { return member<&record_of<V>::aggregates>(*this); }

    [[nodiscard]] std::span<const runir::kr::datalog::Arithmetic> arithmetic() const
    { return { member<&record_of<V>::arithmetic>(*this).data(), member<&record_of<V>::arithmetic>(*this).size() }; }
};

}  // namespace urd

#endif
