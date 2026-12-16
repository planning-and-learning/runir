// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_MEASURE_BUILDER_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_MEASURE_BUILDER_HPP_

#include "runir/kr/measures/syntax/measure_data.hpp"
#include "runir/kr/measures/syntax/measure_view.hpp"
#include "runir/kr/measures/inputs/syntax/input_builder.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of a measure: its record's members, each the counterpart of its record's.
template<runir::kr::measures::MeasureTag Tag, typename C>
struct builder<runir::kr::measures::Measure<Tag>, C>
{
    urd::key<runir::kr::measures::Measure<Tag>> index;
    urd::child<runir::kr::measures::inputs::Input, C> operand;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &builder::operand>> {}; }
};

}  // namespace urd

#endif
