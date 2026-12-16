// Copyright (C) 2026 Dominik Drexler
// SPDX-License-Identifier: AGPL-3.0-only

#ifndef RUNIR_KR_RELATIONAL_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_
#define RUNIR_KR_RELATIONAL_OUTPUTS_SYNTAX_FEATURE_BUILDER_HPP_

#include "runir/kr/relational/outputs/syntax/feature_data.hpp"
#include "runir/kr/relational/outputs/syntax/feature_view.hpp"

#include <urd/elements/children.hpp>

namespace urd
{

/// The builder of a relational feature: its record's members, each the counterpart of its record's.
template<runir::kr::relational::outputs::OutputCategory Category, typename C>
struct builder<runir::kr::relational::outputs::ConcreteFeature<Category>, C>
{
    urd::key<runir::kr::relational::outputs::ConcreteFeature<Category>> index;
    urd::child<runir::kr::relational::expression::Query<>, C> query;

    static constexpr auto fields() noexcept { return urd::Fields<urd::field<"query", &builder::query>> {}; }
};

}  // namespace urd

#endif
