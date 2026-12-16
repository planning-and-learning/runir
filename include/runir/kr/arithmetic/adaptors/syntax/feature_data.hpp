// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_ADAPTORS_SYNTAX_FEATURE_DATA_HPP_
#define RUNIR_KR_ARITHMETIC_ADAPTORS_SYNTAX_FEATURE_DATA_HPP_

#include "runir/kr/arithmetic/adaptors/declarations.hpp"
#include "runir/kr/arithmetic/syntax/data.hpp"

#include <urd/elements/flat_containers.hpp>

#include <utility>

namespace urd
{

template<runir::kr::arithmetic::adaptors::ArithmeticCategory Category>
struct data<runir::kr::arithmetic::adaptors::ConcreteFeature<Category>>
{
    urd::key<runir::kr::arithmetic::adaptors::ConcreteFeature<Category>> index;
    urd::index_variant<runir::kr::arithmetic::adaptors::ExpressionTypes<Category>> expression;

    data() = default;

    explicit data(urd::index_variant<runir::kr::arithmetic::adaptors::ExpressionTypes<Category>> expression_) : index(), expression(std::move(expression_)) {}

    data(const data& other) = delete;
    data& operator=(const data& other) = delete;
    data(data&& other) noexcept = default;
    data& operator=(data&& other) noexcept = default;
    ~data() = default;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &data::expression>> {}; }

    static constexpr auto cista_members() noexcept { return urd::cista_members_of<data>(); }

    [[nodiscard]] urd::key<runir::kr::arithmetic::adaptors::ConcreteFeature<Category>> key() const noexcept
    { return urd::key<runir::kr::arithmetic::adaptors::ConcreteFeature<Category>>(index); }
};

}  // namespace urd

#endif
