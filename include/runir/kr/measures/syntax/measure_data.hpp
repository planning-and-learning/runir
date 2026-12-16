// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_MEASURE_DATA_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_MEASURE_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/measures/declarations.hpp"
#include "runir/kr/measures/inputs/syntax/input_data.hpp"

#include <urd/elements/flat_containers.hpp>

namespace urd
{

template<runir::kr::measures::MeasureTag Tag>
struct data<runir::kr::measures::Measure<Tag>>
{
    urd::key<runir::kr::measures::Measure<Tag>> index;
    urd::index<runir::kr::measures::inputs::Input> operand;

    data() = default;

    explicit data(urd::index<runir::kr::measures::inputs::Input> operand_) : index(), operand(operand_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &data::operand>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::measures::Measure<Tag>> key() const noexcept { return urd::key<runir::kr::measures::Measure<Tag>>(index); }
};

}  // namespace urd

#endif
