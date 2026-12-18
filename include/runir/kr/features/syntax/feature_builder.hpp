// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_FEATURES_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/features/syntax/feature_data.hpp"
#include "runir/kr/features/syntax/feature_view.hpp"

#include <boost/mp11.hpp>
#include <optional>
#include <urd/elements/children.hpp>
#include <urd/elements/pack.hpp>
#include <utility>
#include <variant>
#include <vector>

namespace urd
{

/// The builder of Feature: its record's members, each the counterpart of its record's.
template<runir::kr::features::FeatureTag FeatureTag, typename C>
struct builder<runir::kr::features::Feature<FeatureTag>, C>
{
    urd::key<runir::kr::features::Feature<FeatureTag>> index;
    boost::mp11::mp_apply<std::variant,
                          boost::mp11::mp_transform_q<boost::mp11::mp_bind_back<urd::child, C>, runir::kr::features::ConcreteFeatureTypes<FeatureTag>>>
        variant;
    urd::flat_string symbol;
    bool is_static {};

    static constexpr auto fields() noexcept
    { return urd::Fields<urd::field<"variant", &builder::variant>, urd::field<"symbol", &builder::symbol>, urd::field<"is_static", &builder::is_static>> {}; }

    static constexpr auto identifying_members() noexcept { return urd::Members<&builder::variant, &builder::symbol> {}; }
};

}  // namespace urd

#endif
