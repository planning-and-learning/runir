// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_OUTPUTS_SYNTAX_FEATURE_DATA_HPP_
#define RUNIR_KR_ARITHMETIC_OUTPUTS_SYNTAX_FEATURE_DATA_HPP_

#include "runir/kr/arithmetic/outputs/declarations.hpp"
#include "runir/kr/arithmetic/syntax/constant_data.hpp"
#include "runir/kr/arithmetic/syntax/binary_operator_data.hpp"

#include <urd/elements/flat_containers.hpp>

#include <utility>

namespace urd
{

template<runir::kr::arithmetic::outputs::OutputCategory Category>
struct data<runir::kr::arithmetic::outputs::ConcreteFeature<Category>>
{
    urd::key<runir::kr::arithmetic::outputs::ConcreteFeature<Category>> index;
    urd::index_variant<runir::kr::arithmetic::outputs::ExpressionTypes<Category>> expression;

    data() = default;

    explicit data(urd::index_variant<runir::kr::arithmetic::outputs::ExpressionTypes<Category>> expression_) : index(), expression(std::move(expression_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &data::expression>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::arithmetic::outputs::ConcreteFeature<Category>> key() const noexcept
    { return urd::key<runir::kr::arithmetic::outputs::ConcreteFeature<Category>>(index); }
};

}  // namespace urd

#endif
