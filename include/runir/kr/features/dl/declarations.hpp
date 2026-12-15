// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_FEATURES_DL_DECLARATIONS_HPP_
#define RUNIR_KR_FEATURES_DL_DECLARATIONS_HPP_

#include <string_view>
#include <urd/elements/concepts.hpp>

namespace runir::kr::features::dl
{

/// A description-logic feature of FeatureTag: a DL constructor of its category, or a DL query for a query feature.
template<typename FeatureTag>
struct ConcreteFeature
{
    static constexpr std::string_view name = urd::joined_name<"ConcreteFeature", FeatureTag::name>;
    using storage = urd::interned;
};

}  // namespace runir::kr::features::dl

#endif
