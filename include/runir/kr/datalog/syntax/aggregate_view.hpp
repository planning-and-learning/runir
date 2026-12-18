// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DATALOG_SYNTAX_AGGREGATE_VIEW_HPP_
#define RUNIR_KR_DATALOG_SYNTAX_AGGREGATE_VIEW_HPP_

#include "runir/kr/datalog/syntax/aggregate_data.hpp"

#include <span>
#include <string_view>
#include <urd/elements/view.hpp>

namespace urd
{

template<typename V>
struct view_mixin<runir::kr::datalog::Aggregate, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    [[nodiscard]] auto function() const { return self().template member<&urd::record_of<V>::function>(); }

    [[nodiscard]] ygg::uint_t result() const { return self().template member<&urd::record_of<V>::result>(); }

    [[nodiscard]] ygg::uint_t value() const { return self().template member<&urd::record_of<V>::value>(); }

    [[nodiscard]] auto atoms() const { return self().template member<&urd::record_of<V>::atoms>(); }

    [[nodiscard]] auto negated() const { return self().template member<&urd::record_of<V>::negated>(); }

    [[nodiscard]] std::span<const runir::kr::datalog::Comparison> comparisons() const
    { return { self().template member<&urd::record_of<V>::comparisons>().data(), self().template member<&urd::record_of<V>::comparisons>().size() }; }

    [[nodiscard]] std::span<const runir::kr::datalog::Arithmetic> arithmetic() const
    { return { self().template member<&urd::record_of<V>::arithmetic>().data(), self().template member<&urd::record_of<V>::arithmetic>().size() }; }
};

}  // namespace urd

namespace runir::kr::datalog
{
using AggregateView = urd::index_view<Aggregate, Repository>;
}  // namespace runir::kr::datalog

#endif
