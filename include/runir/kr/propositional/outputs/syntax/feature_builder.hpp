// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_PROPOSITIONAL_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_PROPOSITIONAL_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/propositional/outputs/syntax/feature_data.hpp"
#include "runir/kr/propositional/outputs/syntax/feature_view.hpp"
#include "runir/kr/propositional/syntax/atom_builder.hpp"
#include "runir/kr/propositional/syntax/constant_builder.hpp"
#include "runir/kr/propositional/syntax/not_builder.hpp"
#include "runir/kr/propositional/syntax/binary_operator_builder.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of a propositional feature: its record's members, each the counterpart of its record's.
template<runir::kr::propositional::outputs::OutputCategory Category, typename C>
struct builder<runir::kr::propositional::outputs::ConcreteFeature<Category>, C>
{
    urd::key<runir::kr::propositional::outputs::ConcreteFeature<Category>> index;
    urd::child_variant<runir::kr::propositional::ExpressionTypes, C> expression;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &builder::expression>> {}; }
};

}  // namespace urd

#endif
