// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_DESCRIPTION_LOGIC_ADAPTORS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/description_logic/declarations.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_data.hpp"
#include "runir/kr/description_logic/adaptors/syntax/feature_view.hpp"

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
struct builder<runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>, C>
{
    urd::key<runir::kr::description_logic::adaptors::ConcreteFeature<FeatureTag>> index;
    urd::child_variant<typename runir::kr::description_logic::adaptors::FeatureExpression<FeatureTag>::Types, ::runir::kr::description_logic::Repository> feature;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"feature", &builder::feature>> {}; }
};

}  // namespace urd

#endif
