// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_ADAPTORS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_MEASURES_ADAPTORS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/measures/adaptors/syntax/feature_data.hpp"
#include "runir/kr/measures/adaptors/syntax/feature_view.hpp"
#include "runir/kr/measures/syntax/measure_builder.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of a measure feature: its record's members, each the counterpart of its record's.
template<runir::kr::measures::adaptors::MeasureCategory Category, typename C>
struct builder<runir::kr::measures::adaptors::ConcreteFeature<Category>, C>
{
    urd::key<runir::kr::measures::adaptors::ConcreteFeature<Category>> index;
    urd::child<runir::kr::measures::Measure<runir::kr::measures::adaptors::MeasureTagOf<Category>>, C> expression;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &builder::expression>> {}; }
};

}  // namespace urd

#endif
