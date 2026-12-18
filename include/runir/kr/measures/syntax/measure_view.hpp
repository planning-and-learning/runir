// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_MEASURE_VIEW_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_MEASURE_VIEW_HPP_

#include "runir/kr/measures/syntax/measure_data.hpp"
#include "runir/kr/measures/inputs/syntax/input_view.hpp"

#include <urd/elements/view.hpp>
#include <fmt/base.h>
#include <yggdrasil/formatting/without_format_spec.hpp>

namespace urd
{

template<runir::kr::measures::MeasureTag Tag, typename V>
struct view_mixin<runir::kr::measures::Measure<Tag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return self().template member<&urd::record_of<V>::is_static>(); }
    /// The input it measures.
    auto operand() const { return self().template member<&urd::record_of<V>::operand>(); }
};

template<typename V>
struct view_mixin<runir::kr::measures::Measure<runir::kr::measures::MinTag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// Whether it is constant for a fixed task (stored: prepare_for_insert).
    [[nodiscard]] bool is_static() const noexcept { return self().template member<&urd::record_of<V>::is_static>(); }
    /// The input it measures.
    auto operand() const { return self().template member<&urd::record_of<V>::operand>(); }
    /// The column it reads (position).
    auto column() const { return self().template member<&urd::record_of<V>::column>(); }
};

}  // namespace urd

/// A measure of its input: (b_nonempty R), (n_count R), (n_min x R). Defined in src/kr/measures/syntax/formatter.cpp.
template<runir::kr::measures::MeasureTag Tag>
struct fmt::formatter<urd::index_view<runir::kr::measures::Measure<Tag>, runir::kr::measures::Repository>> : ygg::without_format_spec
{
    fmt::format_context::iterator format(const urd::index_view<runir::kr::measures::Measure<Tag>, runir::kr::measures::Repository>& value, fmt::format_context& context) const;
};

#endif
