// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_data.hpp"
#include "runir/kr/description_logic/outputs/syntax/feature_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of ConcreteFeature: its record's members, each the counterpart of its record's.
template<runir::kr::features::FeatureTag Category, typename C>
struct builder<runir::kr::description_logic::outputs::ConcreteFeature<Category>, C>
{
    urd::key<runir::kr::description_logic::outputs::ConcreteFeature<Category>> index;
    urd::child_variant<typename runir::kr::description_logic::outputs::FeatureExpression<Category>::Types, ::runir::kr::description_logic::Repository>
        expression;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"expression", &builder::expression>> {}; }
};

}  // namespace urd

#endif
