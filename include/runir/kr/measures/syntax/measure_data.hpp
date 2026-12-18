// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_MEASURES_SYNTAX_MEASURE_DATA_HPP_
#define RUNIR_KR_MEASURES_SYNTAX_MEASURE_DATA_HPP_

#include "runir/kr/features/declarations.hpp"
#include "runir/kr/measures/declarations.hpp"
#include "runir/kr/measures/inputs/syntax/input_data.hpp"

#include <urd/elements/flat_containers.hpp>
#include <yggdrasil/core/config.hpp>

namespace urd
{

template<runir::kr::measures::MeasureTag Tag>
struct data<runir::kr::measures::Measure<Tag>>
{
    urd::key<runir::kr::measures::Measure<Tag>> index;
    urd::index<runir::kr::measures::inputs::Input> operand;
    bool is_static = false;  ///< Derived before insertion (prepare_for_insert): stored, not identifying.

    data() = default;

    data(urd::index<runir::kr::measures::inputs::Input> operand_, bool is_static_) : index(), operand(operand_), is_static(is_static_) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"is_static", &data::is_static>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::measures::Measure<Tag>> key() const noexcept { return urd::key<runir::kr::measures::Measure<Tag>>(index); }
};

/// n_min: also the column it reads (x1 … xk: position 0 … k-1).
template<>
struct data<runir::kr::measures::Measure<runir::kr::measures::MinTag>>
{
    urd::key<runir::kr::measures::Measure<runir::kr::measures::MinTag>> index;
    urd::index<runir::kr::measures::inputs::Input> operand;
    ygg::uint_t column {};
    bool is_static = false;  ///< Derived before insertion (prepare_for_insert): stored, not identifying.

    data() = default;

    data(urd::index<runir::kr::measures::inputs::Input> operand_, ygg::uint_t column_, bool is_static_) :
        index(),
        operand(operand_),
        column(column_),
        is_static(is_static_)
    {
    }

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"operand", &data::operand>, urd::field<"column", &data::column>, urd::field<"is_static", &data::is_static>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::measures::Measure<runir::kr::measures::MinTag>> key() const noexcept
    { return urd::key<runir::kr::measures::Measure<runir::kr::measures::MinTag>>(index); }
};

}  // namespace urd

#endif
