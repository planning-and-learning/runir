// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_ATOMS_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_ATOMS_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/atoms/outputs/syntax/feature_data.hpp"
#include "runir/kr/atoms/outputs/syntax/feature_view.hpp"
#include "runir/kr/atoms/syntax/atom_builder.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of an atoms feature: its record's members, each the counterpart of its record's.
template<runir::kr::atoms::outputs::OutputCategory Category, typename C>
struct builder<runir::kr::atoms::outputs::ConcreteFeature<Category>, C>
{
    urd::key<runir::kr::atoms::outputs::ConcreteFeature<Category>> index;
    urd::child_variant<runir::kr::atoms::outputs::ExpressionTypes<Category>, C> expression;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &builder::expression>> {}; }
};

}  // namespace urd

#endif
