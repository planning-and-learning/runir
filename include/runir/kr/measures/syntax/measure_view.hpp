// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_MEASURE_VIEW_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_MEASURE_VIEW_HPP_

#include "runir/kr/measures/syntax/measure_data.hpp"

#include <urd/elements/view.hpp>

namespace urd
{

template<runir::kr::measures::MeasureTag Tag, typename V>
struct view_mixin<runir::kr::measures::Measure<Tag>, V>
{
private:
    [[nodiscard]] const V& self() const noexcept { return static_cast<const V&>(*this); }

public:
    /// The relation feature it measures, viewed over the features repository (its repository's features()).
    auto operand() const { return self().context().features().view(urd::index<runir::kr::features::Feature<runir::kr::features::RelationTag>>(self().template member<&urd::record_of<V>::operand>().value)); }
};

}  // namespace urd

#endif
