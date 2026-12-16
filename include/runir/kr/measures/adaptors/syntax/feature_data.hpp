// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_ADAPTORS_SYNTAX_FEATURE_DATA_HPP_
#define RUNIR_KR_MEASURES_ADAPTORS_SYNTAX_FEATURE_DATA_HPP_

#include "runir/kr/measures/adaptors/declarations.hpp"

#include <urd/elements/flat_containers.hpp>

namespace urd
{

template<runir::kr::measures::adaptors::MeasureCategory Category>
struct data<runir::kr::measures::adaptors::ConcreteFeature<Category>>
{
    urd::key<runir::kr::measures::adaptors::ConcreteFeature<Category>> index;
    urd::index<runir::kr::measures::Measure<runir::kr::measures::adaptors::MeasureTagOf<Category>>> expression {};

    data() = default;

    explicit data(urd::index<runir::kr::measures::Measure<runir::kr::measures::adaptors::MeasureTagOf<Category>>> expression_) :
        index(),
        expression(expression_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &data::expression>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::measures::adaptors::ConcreteFeature<Category>> key() const noexcept
    { return urd::key<runir::kr::measures::adaptors::ConcreteFeature<Category>>(index); }
};

}  // namespace urd

#endif
