// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ARITHMETIC_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_ARITHMETIC_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/arithmetic/outputs/syntax/feature_data.hpp"
#include "runir/kr/arithmetic/outputs/syntax/feature_view.hpp"
#include "runir/kr/arithmetic/syntax/constant_builder.hpp"
#include "runir/kr/arithmetic/syntax/binary_operator_builder.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of an arithmetic feature: its record's members, each the counterpart of its record's.
template<runir::kr::arithmetic::outputs::OutputCategory Category, typename C>
struct builder<runir::kr::arithmetic::outputs::ConcreteFeature<Category>, C>
{
    urd::key<runir::kr::arithmetic::outputs::ConcreteFeature<Category>> index;
    urd::child_variant<runir::kr::arithmetic::outputs::ExpressionTypes<Category>, C> expression;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &builder::expression>> {}; }
};

}  // namespace urd

#endif
