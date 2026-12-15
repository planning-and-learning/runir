// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_FEATURES_DL_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/dl/declarations.hpp"
#include "runir/kr/features/dl/syntax/feature_data.hpp"
#include "runir/kr/features/dl/syntax/feature_view.hpp"

#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of ConcreteFeature: its record's members, each the counterpart of its record's.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
struct builder<runir::kr::features::dl::ConcreteFeature<FeatureTag>, C>
{
    urd::key<runir::kr::features::dl::ConcreteFeature<FeatureTag>> index;
    urd::child<typename runir::kr::features::dl::FeatureExpression<FeatureTag>::Type, ::runir::kr::dl::ConstructorRepository> feature;
    urd::flat_string symbol;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>, urd::field<"symbol", &builder::symbol>> {}; }
};

}  // namespace urd

#endif
