// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_INDEXICALS_ADAPTORS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_INDEXICALS_ADAPTORS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/indexicals/adaptors/syntax/feature_data.hpp"
#include "runir/kr/indexicals/adaptors/syntax/feature_view.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of an indexical feature: its record's members, each the counterpart of its record's.
template<runir::kr::features::FeatureTag Category, typename C>
struct builder<runir::kr::indexicals::adaptors::ConcreteFeature<Category>, C>
{
    urd::key<runir::kr::indexicals::adaptors::ConcreteFeature<Category>> index;
    runir::kr::indexicals::adaptors::Reference<Category> reference;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"reference", &builder::reference>> {}; }
};

}  // namespace urd

#endif
